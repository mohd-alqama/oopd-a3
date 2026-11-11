
#ifndef SNAPSHOT_MANAGER_HPP
#define SNAPSHOT_MANAGER_HPP

#include "snapshot_writer.hpp"

#include <deque>
#include <future>
#include <iostream>
#include <string>
#include <utility>
#include <stdexcept>

class SnapshotManager {
private:
    std::deque<std::future<void>> pending_writes_;
    std::size_t max_pending_writes_;
    std::size_t io_latency_ms_;
    std::size_t failed_writes_ = 0;
    bool verbose_;

    // Wait for the oldest background write to finish.
    void wait_for_oldest() {
        if (pending_writes_.empty()) {
            return;
        }

        try {
            pending_writes_.front().get();
        }
        catch (const std::exception& error) {
            ++failed_writes_;

            std::cerr
                << "Snapshot write failed: "
                << error.what() << '\n';
        }
        catch (...) {
            ++failed_writes_;

            std::cerr
                << "Snapshot write failed: unknown error\n";
        }

        pending_writes_.pop_front();
    }

public:
    SnapshotManager(
        std::size_t max_pending_writes,
        std::size_t io_latency_ms,
        bool verbose = true
    )
        : max_pending_writes_(max_pending_writes),
          io_latency_ms_(io_latency_ms),
          verbose_(verbose) {

        if (max_pending_writes_ == 0) {
            throw std::invalid_argument(
                "Maximum pending writes must be greater than zero"
            );
        }
    }

    // Start writing a copy of the grid in the background.
    void submit(const Grid& grid, const std::string& filename) {
        // Enforce the maximum number of pending writes.
        if (pending_writes_.size() >= max_pending_writes_) {
            wait_for_oldest();
        }

        // Make an independent copy before starting the task.
        Grid snapshot = grid;

        pending_writes_.push_back(
            std::async(
                std::launch::async,
                [snapshot = std::move(snapshot),
                 filename,
                 latency = io_latency_ms_]() {
                    SnapshotWriter::write_ppm(
                        snapshot,
                        filename,
                        latency
                    );
                }
            )
        );

        if (verbose_) {
            std::cout
                << "Snapshot write submitted: "
                << filename << '\n';
        }
    }

    // Wait for all remaining background writes.
    void wait_for_all() {
        while (!pending_writes_.empty()) {
            wait_for_oldest();
        }
    }

    std::size_t failed_writes() const {
        return failed_writes_;
    }
};

#endif
