
#ifndef THREAD_POOL_HPP
#define THREAD_POOL_HPP

#include <condition_variable>
#include <cstddef>
#include <functional>
#include <future>
#include <mutex>
#include <queue>
#include <stdexcept>
#include <thread>
#include <type_traits>
#include <utility>
#include <vector>

class ThreadPool {
private:
    // Worker threads that stay alive until the pool is destroyed.
    std::vector<std::thread> workers_;

    // Tasks waiting to be executed.
    std::queue<std::function<void()>> tasks_;

    // Synchronizes access to the task queue.
    std::mutex queue_mutex_;
    std::condition_variable condition_;

    // Tells workers when the pool is shutting down.
    bool stopping_ = false;

public:
    // Start the requested number of worker threads.
    explicit ThreadPool(std::size_t thread_count) {
        if (thread_count == 0) {
            throw std::invalid_argument(
                "Thread pool must have at least one worker"
            );
        }

        for (std::size_t i = 0; i < thread_count; ++i) {
            workers_.emplace_back([this]() {
                while (true) {
                    std::function<void()> task;

                    {
                        std::unique_lock<std::mutex> lock(
                            queue_mutex_
                        );

                        condition_.wait(lock, [this]() {
                            return stopping_ || !tasks_.empty();
                        });

                        if (stopping_ && tasks_.empty()) {
                            return;
                        }

                        task = std::move(tasks_.front());
                        tasks_.pop();
                    }

                    // Execute outside the queue lock.
                    task();
                }
            });
        }
    }

    // Prevent copying a pool.
    ThreadPool(const ThreadPool&) = delete;
    ThreadPool& operator=(const ThreadPool&) = delete;

    // Add a task and return a future for its result.
    template <typename Function>
    auto enqueue(Function&& function)
        -> std::future<typename std::invoke_result<
            Function
        >::type> {

        using ResultType = typename std::invoke_result<
            Function
        >::type;

        auto task = std::make_shared<
            std::packaged_task<ResultType()>
        >(std::forward<Function>(function));

        std::future<ResultType> result = task->get_future();

        {
            std::lock_guard<std::mutex> lock(queue_mutex_);

            if (stopping_) {
                throw std::runtime_error(
                    "Cannot enqueue task: thread pool is stopping"
                );
            }

            tasks_.emplace([task]() {
                (*task)();
            });
        }

        condition_.notify_one();

        return result;
    }

    // Stop workers and wait for them to finish.
    ~ThreadPool() {
        {
            std::lock_guard<std::mutex> lock(queue_mutex_);
            stopping_ = true;
        }

        condition_.notify_all();

        for (std::thread& worker : workers_) {
            if (worker.joinable()) {
                worker.join();
            }
        }
    }
};

#endif
