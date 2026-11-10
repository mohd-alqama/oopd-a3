
#include "thread_pool.hpp"

#include <iostream>
#include <vector>
#include <future>

int main() {
    ThreadPool pool(3);

    std::vector<std::future<int>> results;

    // Submit 10 tasks to a pool with only 3 workers.
    for (int i = 1; i <= 10; ++i) {
        results.push_back(pool.enqueue([i]() {
            return i * i;
        }));
    }

    int total = 0;

    // Wait for every task and collect its result.
    for (auto& result : results) {
        total += result.get();
    }

    std::cout << "Number of tasks: " << results.size() << '\n';
    std::cout << "Sum of squared numbers: " << total << '\n';

    return 0;
}
