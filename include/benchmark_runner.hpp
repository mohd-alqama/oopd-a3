
#ifndef BENCHMARK_RUNNER_HPP
#define BENCHMARK_RUNNER_HPP

#include "config.hpp"
#include "grid.hpp"
#include "initialization.hpp"
#include "simulation.hpp"
#include "thread_pool.hpp"
#include "snapshot_manager.hpp"
#include "snapshot_writer.hpp"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <fstream>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <thread>
#include <utility>
#include <vector>

// ============================================================
// Shared benchmark helpers
// ============================================================

inline constexpr std::size_t benchmark_repetitions = 5;
inline constexpr std::size_t benchmark_days = 200;
inline constexpr std::size_t benchmark_workers = 6;

inline void prepare_benchmark_directories() {
    // The results/csv directory is created by the project scripts.
}

inline double run_d3_timed_simulation(
    const Config& config,
    std::size_t grid_size,
    const std::string& model,
    std::size_t chunks,
    const std::string& strategy
) {
    Grid initial_grid(grid_size);

    Initialization::initialize(
        initial_grid,
        config.vaccination_rate,
        config.initial_infected,
        config.seed
    );

    Simulation simulation(
        std::move(initial_grid),
        config.seed,
        config.infectious_days,
        config.mu,
        config.beta,
        config.mask_factor,
        config.lockdown_factor,
        config.lockdown_on,
        config.lockdown_off
    );

    // Create the persistent pool outside the timed interval.
    std::unique_ptr<ThreadPool> owned_pool;

    if (model == "thread-pool") {
        owned_pool = std::make_unique<ThreadPool>(
            benchmark_workers
        );
    }

    Statistics statistics;

    const auto start_time = std::chrono::steady_clock::now();

    for (std::size_t day = 1; day <= benchmark_days; ++day) {
        const double beta_eff = simulation.effective_beta();

        if (model == "sequential") {
            statistics = simulation.simulate_day(day, beta_eff);
        }
        else if (model == "thread-per-day") {
            statistics = simulation.simulate_day_threaded(
                day,
                beta_eff,
                chunks
            );
        }
        else if (model == "thread-pool") {
            statistics = simulation.simulate_day_pool(
                day,
                beta_eff,
                chunks,
                *owned_pool,
                strategy
            );
        }
        else {
            throw std::invalid_argument(
                "Unknown D3 benchmark model"
            );
        }

        simulation.update_lockdown(statistics);
    }

    const auto end_time = std::chrono::steady_clock::now();

    const std::chrono::duration<double> elapsed =
        end_time - start_time;

    return elapsed.count();
}

inline void write_d3_header(std::ofstream& output) {
    output
        << "experiment,grid_size,model,strategy,workers,"
        << "chunks,repeat,elapsed_seconds\n";
}

inline void write_d3_result(
    std::ofstream& output,
    const std::string& experiment,
    std::size_t grid_size,
    const std::string& model,
    const std::string& strategy,
    std::size_t workers,
    std::size_t chunks,
    std::size_t repeat,
    double elapsed
) {
    output
        << experiment << ','
        << grid_size << ','
        << model << ','
        << strategy << ','
        << workers << ','
        << chunks << ','
        << repeat << ','
        << std::fixed << std::setprecision(6)
        << elapsed << '\n';

    output.flush();
}

// ============================================================
// Part D1: Strong Scaling Benchmark
// ============================================================

inline int run_performance_benchmark(const Config& config) {
    constexpr std::size_t benchmark_size = 4000;
    constexpr std::size_t benchmark_days_d1 = 200;

    std::cout << "Part D1: Strong Scaling Benchmark\n";
    std::cout << "Grid size: " << benchmark_size
              << " x " << benchmark_size << '\n';
    std::cout << "Simulation days: "
              << benchmark_days_d1 << '\n';
    std::cout << "Worker threads: "
              << config.threads << '\n';
    std::cout << "Partition strategy: row-strips\n";

    Grid initial_grid(benchmark_size);

    Initialization::initialize(
        initial_grid,
        config.vaccination_rate,
        config.initial_infected,
        config.seed
    );

    Simulation simulation(
        std::move(initial_grid),
        config.seed,
        config.infectious_days,
        config.mu,
        config.beta,
        config.mask_factor,
        config.lockdown_factor,
        config.lockdown_on,
        config.lockdown_off
    );

    ThreadPool pool(config.threads);

    const std::size_t chunks = config.threads;

    Statistics statistics;

    const auto start_time = std::chrono::steady_clock::now();

    for (std::size_t day = 1; day <= benchmark_days_d1; ++day) {
        const double beta_eff = simulation.effective_beta();

        statistics = simulation.simulate_day_pool(
            day,
            beta_eff,
            chunks,
            pool,
            "row-strips"
        );

        simulation.update_lockdown(statistics);
    }

    const auto end_time = std::chrono::steady_clock::now();

    const std::chrono::duration<double> elapsed =
        end_time - start_time;

    std::cout << std::fixed << std::setprecision(6);
    std::cout << "\nBenchmark completed.\n";
    std::cout << "Elapsed time: " << elapsed.count()
              << " seconds\n";
    std::cout << "Final infected: "
              << statistics.infected << '\n';
    std::cout << "Final recovered: "
              << statistics.recovered << '\n';
    std::cout << "Final deaths: "
              << statistics.dead << '\n';

    return 0;
}

// ============================================================
// Part D2: Weak Scaling Benchmark
// ============================================================

inline int run_weak_scaling_benchmark(const Config& config) {
    constexpr std::size_t weak_benchmark_days = 200;

    std::size_t benchmark_size = 0;

    switch (config.threads) {
        case 1: benchmark_size = 1000; break;
        case 2: benchmark_size = 1414; break;
        case 4: benchmark_size = 2000; break;
        case 8: benchmark_size = 2828; break;
        case 16: benchmark_size = 4000; break;

        default:
            std::cerr
                << "Unsupported worker count for Part D2. "
                << "Use 1, 2, 4, 8, or 16 workers.\n";
            return 1;
    }

    const std::size_t total_cells =
        benchmark_size * benchmark_size;

    const double cells_per_worker =
        static_cast<double>(total_cells) /
        static_cast<double>(config.threads);

    std::cout << "Part D2: Weak Scaling Benchmark\n";
    std::cout << "Grid size: " << benchmark_size
              << " x " << benchmark_size << '\n';
    std::cout << "Total cells: " << total_cells << '\n';
    std::cout << "Worker threads: " << config.threads << '\n';
    std::cout << "Cells per worker: "
              << std::fixed << std::setprecision(0)
              << cells_per_worker << '\n';
    std::cout << "Simulation days: "
              << weak_benchmark_days << '\n';
    std::cout << "Partition strategy: row-strips\n";

    Grid initial_grid(benchmark_size);

    Initialization::initialize(
        initial_grid,
        config.vaccination_rate,
        config.initial_infected,
        config.seed
    );

    Simulation simulation(
        std::move(initial_grid),
        config.seed,
        config.infectious_days,
        config.mu,
        config.beta,
        config.mask_factor,
        config.lockdown_factor,
        config.lockdown_on,
        config.lockdown_off
    );

    ThreadPool pool(config.threads);

    const std::size_t chunks = config.threads;

    Statistics statistics;

    const auto start_time = std::chrono::steady_clock::now();

    for (std::size_t day = 1; day <= weak_benchmark_days; ++day) {
        const double beta_eff = simulation.effective_beta();

        statistics = simulation.simulate_day_pool(
            day,
            beta_eff,
            chunks,
            pool,
            "row-strips"
        );

        simulation.update_lockdown(statistics);
    }

    const auto end_time = std::chrono::steady_clock::now();

    const std::chrono::duration<double> elapsed =
        end_time - start_time;

    std::cout << std::fixed << std::setprecision(6);
    std::cout << "\nWeak-scaling benchmark completed.\n";
    std::cout << "Elapsed time: " << elapsed.count()
              << " seconds\n";
    std::cout << "Final infected: "
              << statistics.infected << '\n';
    std::cout << "Final recovered: "
              << statistics.recovered << '\n';
    std::cout << "Final deaths: "
              << statistics.dead << '\n';

    return 0;
}

// ============================================================
// Part D3.1: Chunk Count Benchmark
// ============================================================

inline int run_d3_chunks(const Config& config) {
    constexpr std::size_t grid_size = 1000;

    const std::vector<std::size_t> chunk_counts = {
        6, 12, 24, 48, 96, 192, 384
    };

    const std::string filename =
        "results/csv/part_d3_chunks.csv";

    std::ofstream output(filename);

    if (!output) {
        throw std::runtime_error(
            "Could not open D3 chunk benchmark CSV"
        );
    }

    write_d3_header(output);

    std::cout << "\nPart D3.1: Chunk Count Benchmark\n";
    std::cout << "Grid: " << grid_size << " x "
              << grid_size << '\n';
    std::cout << "Workers: " << benchmark_workers << '\n';
    std::cout << "Days: " << benchmark_days << '\n';
    std::cout << "Repetitions: "
              << benchmark_repetitions << "\n\n";

    for (const std::size_t chunks : chunk_counts) {
        for (std::size_t repeat = 1;
             repeat <= benchmark_repetitions;
             ++repeat) {

            const double elapsed = run_d3_timed_simulation(
                config,
                grid_size,
                "thread-pool",
                chunks,
                "row-strips"
            );

            write_d3_result(
                output,
                "chunks",
                grid_size,
                "thread-pool",
                "row-strips",
                benchmark_workers,
                chunks,
                repeat,
                elapsed
            );

            std::cout
                << "Chunks: " << std::setw(3) << chunks
                << " | Repeat: " << repeat
                << " | Time: " << std::fixed
                << std::setprecision(4)
                << elapsed << " seconds\n";
        }
    }

    std::cout << "\nCSV saved to: " << filename << '\n';

    return 0;
}

// ============================================================
// Part D3.2: Partition Strategy Benchmark
// ============================================================

inline int run_d3_partitions(const Config& config) {
    constexpr std::size_t grid_size = 1000;
    constexpr std::size_t chunks = 6;

    const std::vector<std::string> strategies = {
        "row-strips",
        "blocks",
        "interleaved"
    };

    const std::string filename =
        "results/csv/part_d3_partitions.csv";

    std::ofstream output(filename);

    if (!output) {
        throw std::runtime_error(
            "Could not open D3 partition benchmark CSV"
        );
    }

    write_d3_header(output);

    std::cout << "\nPart D3.2: Partition Strategy Benchmark\n";
    std::cout << "Grid: " << grid_size << " x "
              << grid_size << '\n';
    std::cout << "Workers: " << benchmark_workers << '\n';
    std::cout << "Days: " << benchmark_days << '\n';
    std::cout << "Repetitions: "
              << benchmark_repetitions << "\n\n";

    for (const std::string& strategy : strategies) {
        for (std::size_t repeat = 1;
             repeat <= benchmark_repetitions;
             ++repeat) {

            const double elapsed = run_d3_timed_simulation(
                config,
                grid_size,
                "thread-pool",
                chunks,
                strategy
            );

            write_d3_result(
                output,
                "partitions",
                grid_size,
                "thread-pool",
                strategy,
                benchmark_workers,
                chunks,
                repeat,
                elapsed
            );

            const std::size_t tasks =
                (strategy == "blocks") ? chunks * chunks : chunks;

            std::cout
                << "Strategy: " << std::setw(12) << strategy
                << " | Tasks: " << std::setw(3) << tasks
                << " | Repeat: " << repeat
                << " | Time: " << std::fixed
                << std::setprecision(4)
                << elapsed << " seconds\n";
        }
    }

    std::cout << "\nCSV saved to: " << filename << '\n';

    return 0;
}

// ============================================================
// Part D3.3: Threading Model Benchmark
// ============================================================

inline int run_d3_models(const Config& config) {
    const std::vector<std::size_t> grid_sizes = {
        50, 100, 200, 300, 500, 750, 1000
    };

    const std::vector<std::string> models = {
        "sequential",
        "thread-per-day",
        "thread-pool"
    };

    const std::string filename =
        "results/csv/part_d3_models.csv";

    std::ofstream output(filename);

    if (!output) {
        throw std::runtime_error(
            "Could not open D3 threading model benchmark CSV"
        );
    }

    write_d3_header(output);

    std::cout << "\nPart D3.3: Threading Model Benchmark\n";
    std::cout << "Workers: " << benchmark_workers << '\n';
    std::cout << "Days: " << benchmark_days << '\n';
    std::cout << "Repetitions: "
              << benchmark_repetitions << "\n\n";

    for (const std::size_t grid_size : grid_sizes) {
        for (const std::string& model : models) {
            for (std::size_t repeat = 1;
                 repeat <= benchmark_repetitions;
                 ++repeat) {

                const double elapsed = run_d3_timed_simulation(
                    config,
                    grid_size,
                    model,
                    benchmark_workers,
                    "row-strips"
                );

                write_d3_result(
                    output,
                    "models",
                    grid_size,
                    model,
                    "row-strips",
                    benchmark_workers,
                    benchmark_workers,
                    repeat,
                    elapsed
                );

                std::cout
                    << "Grid: " << std::setw(4) << grid_size
                    << " | Model: " << std::setw(15) << model
                    << " | Repeat: " << repeat
                    << " | Time: " << std::fixed
                    << std::setprecision(5)
                    << elapsed << " seconds\n";
            }
        }
    }

    std::cout << "\nCSV saved to: " << filename << '\n';

    return 0;
}

// ============================================================
// Part D3: Benchmark Dispatcher
// ============================================================

inline int run_d3_benchmark(const Config& config) {
    if (config.d3_experiment == "chunks") {
        return run_d3_chunks(config);
    }

    if (config.d3_experiment == "partitions") {
        return run_d3_partitions(config);
    }

    if (config.d3_experiment == "models") {
        return run_d3_models(config);
    }

    throw std::invalid_argument(
        "Unknown D3 experiment. Choose chunks, partitions, or models"
    );
}

// ============================================================
// Part D4: Parallelism Within Runs Versus Across Runs
// ============================================================

struct D4Run {
    double beta;
    double vaccination;
    std::uint64_t seed;
    std::unique_ptr<Simulation> simulation;
};

// Prepare all 32 independent simulations before timing.
inline std::vector<D4Run> prepare_d4_runs(const Config& config) {
    constexpr std::size_t grid_size = 300;

    const std::vector<double> beta_values = {
        0.04, 0.08, 0.12, 0.16
    };

    const std::vector<double> vaccination_values = {
        0.0, 0.2
    };

    const std::vector<std::uint64_t> seeds = {
        42, 43, 44, 45
    };

    std::vector<D4Run> runs;
    runs.reserve(32);

    for (const double beta : beta_values) {
        for (const double vaccination : vaccination_values) {
            for (const std::uint64_t seed : seeds) {
                Grid initial_grid(grid_size);

                Initialization::initialize(
                    initial_grid,
                    vaccination,
                    config.initial_infected,
                    seed
                );

                auto simulation = std::make_unique<Simulation>(
                    std::move(initial_grid),
                    seed,
                    config.infectious_days,
                    config.mu,
                    beta,
                    config.mask_factor,
                    config.lockdown_factor,
                    config.lockdown_on,
                    config.lockdown_off
                );

                runs.push_back({
                    beta,
                    vaccination,
                    seed,
                    std::move(simulation)
                });
            }
        }
    }

    return runs;
}

// Execute one complete independent simulation.
// The controller thread participates in the grid work.
// The pool contains T-1 additional workers.
inline void execute_d4_run(
    Simulation& simulation,
    std::size_t maximum_days,
    std::size_t threads_per_run,
    ThreadPool* pool
) {
    for (std::size_t day = 1; day <= maximum_days; ++day) {
        const double beta_eff = simulation.effective_beta();

        Statistics statistics;

        if (threads_per_run == 1) {
            statistics = simulation.simulate_day(
                day,
                beta_eff
            );
        }
        else {
            statistics = simulation.simulate_day_pool_cooperative(
                day,
                beta_eff,
                threads_per_run,
                *pool
            );
        }

        simulation.update_lockdown(statistics);

        // Stop this run when no infected people remain.
        if (statistics.infected == 0) {
            break;
        }
    }
}

// Run all 32 simulations using one R x T allocation.
inline double run_d4_allocation(
    const Config& config,
    std::size_t concurrent_runs,
    std::size_t threads_per_run
) {
    constexpr std::size_t maximum_days = 100;

    if (concurrent_runs * threads_per_run != benchmark_workers) {
        throw std::invalid_argument(
            "D4 allocation must use exactly six workers"
        );
    }

    // Prepare simulations outside the timed interval.
    std::vector<D4Run> runs = prepare_d4_runs(config);

    // Each run slot has T-1 persistent pool workers.
    // Its controller thread supplies the remaining worker.
    std::vector<std::unique_ptr<ThreadPool>> pools(
        concurrent_runs
    );

    for (std::size_t slot = 0; slot < concurrent_runs; ++slot) {
        if (threads_per_run > 1) {
            pools[slot] = std::make_unique<ThreadPool>(
                threads_per_run - 1
            );
        }
    }

    std::atomic<std::size_t> next_run{0};
    std::atomic<std::size_t> completed_runs{0};
    std::atomic<bool> start_flag{false};

    std::vector<std::thread> controllers;
    controllers.reserve(concurrent_runs);

    // Create controller threads before timing.
    for (std::size_t slot = 0; slot < concurrent_runs; ++slot) {
        controllers.emplace_back(
            [&, slot]() {
                // Wait until the timed interval begins.
                while (!start_flag.load(std::memory_order_acquire)) {
                    std::this_thread::yield();
                }

                while (true) {
                    const std::size_t run_index =
                        next_run.fetch_add(1);

                    if (run_index >= runs.size()) {
                        break;
                    }

                    execute_d4_run(
                        *runs[run_index].simulation,
                        maximum_days,
                        threads_per_run,
                        pools[slot].get()
                    );

                    completed_runs.fetch_add(1);
                }
            }
        );
    }

    const auto start_time = std::chrono::steady_clock::now();

    // Release all controllers at the beginning of timing.
    start_flag.store(true, std::memory_order_release);

    // Wait for all 32 simulations to finish.
    for (std::thread& controller : controllers) {
        controller.join();
    }

    const auto end_time = std::chrono::steady_clock::now();

    if (completed_runs.load() != 32) {
        throw std::runtime_error(
            "D4 did not complete all 32 simulations"
        );
    }

    const std::chrono::duration<double> elapsed =
        end_time - start_time;

    return elapsed.count();
}

// Run the four physical-core allocations, five times each.
inline int run_d4_benchmark(const Config& config) {
    const std::vector<std::pair<std::size_t, std::size_t>> allocations = {
        {1, 6},
        {2, 3},
        {3, 2},
        {6, 1}
    };

    const std::string filename =
        "results/csv/part_d4_parallelism.csv";

    std::ofstream output(filename);

    if (!output) {
        throw std::runtime_error(
            "Could not open D4 benchmark CSV"
        );
    }

    output
        << "concurrent_runs,threads_per_run,repeat,"
        << "completed_runs,elapsed_seconds,runs_per_second\n";

    std::cout
        << "\nPart D4: Parallelism Within Runs Versus Across Runs\n";

    std::cout << "Physical cores: "
              << benchmark_workers << '\n';
    std::cout << "Independent simulations: 32\n";
    std::cout << "Grid size: 300 x 300\n";
    std::cout << "Maximum days per simulation: 100\n";
    std::cout << "Early stopping: enabled\n";
    std::cout << "Repetitions per allocation: "
              << benchmark_repetitions << '\n';
    std::cout
        << "Timing excludes grid initialization and pool creation.\n\n";

    std::cout << std::fixed << std::setprecision(4);

    for (const auto& allocation : allocations) {
        const std::size_t concurrent_runs = allocation.first;
        const std::size_t threads_per_run = allocation.second;

        std::cout
            << "Allocation: " << concurrent_runs
            << " runs x " << threads_per_run
            << " threads per run\n";

        for (std::size_t repeat = 1;
             repeat <= benchmark_repetitions;
             ++repeat) {

            const double elapsed = run_d4_allocation(
                config,
                concurrent_runs,
                threads_per_run
            );

            const double throughput = 32.0 / elapsed;

            output
                << concurrent_runs << ','
                << threads_per_run << ','
                << repeat << ','
                << 32 << ','
                << std::fixed << std::setprecision(6)
                << elapsed << ','
                << throughput << '\n';

            output.flush();

            std::cout
                << "  Repeat " << repeat
                << " | Time: " << elapsed
                << " seconds | Throughput: "
                << throughput << " runs/second\n";
        }

        std::cout << '\n';
    }

    std::cout << "D4 benchmark completed.\n";
    std::cout << "CSV saved to: " << filename << '\n';

    return 0;
}

// ============================================================
// Part D5: Snapshot I/O Benchmark
// ============================================================

inline double run_d5_measurement(
    const Config& config,
    const std::string& mode,
    std::size_t snapshot_interval,
    std::size_t io_latency_ms,
    std::size_t max_pending_writes,
    std::size_t& snapshots_written,
    std::size_t& failed_writes
) {
    constexpr std::size_t grid_size = 300;
    constexpr std::size_t simulation_days = 100;

    // Prepare the grid and simulation before timing.
    Grid initial_grid(grid_size);

    Initialization::initialize(
        initial_grid,
        config.vaccination_rate,
        config.initial_infected,
        config.seed
    );

    Simulation simulation(
        std::move(initial_grid),
        config.seed,
        config.infectious_days,
        config.mu,
        config.beta,
        config.mask_factor,
        config.lockdown_factor,
        config.lockdown_on,
        config.lockdown_off
    );

    // Prepare output directories and the async manager before timing.
    std::string snapshot_directory;

    if (mode != "none") {
        snapshot_directory =
            "results/snapshots_d5/" + mode +
            "_K" + std::to_string(snapshot_interval) +
            "_L" + std::to_string(io_latency_ms) +
            "_Q" + std::to_string(max_pending_writes);

        std::filesystem::create_directories(snapshot_directory);
    }

    std::unique_ptr<SnapshotManager> manager;

    if (mode == "async") {
        manager = std::make_unique<SnapshotManager>(
            max_pending_writes,
            io_latency_ms,
            false
        );
    }

    snapshots_written = 0;
    failed_writes = 0;

    // Start timing after setup is complete.
    const auto start_time = std::chrono::steady_clock::now();

    for (std::size_t day = 1; day <= simulation_days; ++day) {
        const double beta_eff = simulation.effective_beta();

        const Statistics stats = simulation.simulate_day(
            day,
            beta_eff
        );

        if (mode != "none" && day % snapshot_interval == 0) {
            const std::string filename =
                snapshot_directory +
                "/day_" + std::to_string(day) + ".ppm";

            if (mode == "blocking") {
                SnapshotWriter::write_ppm(
                    simulation.get_grid(),
                    filename,
                    io_latency_ms
                );
            }
            else if (mode == "async") {
                manager->submit(
                    simulation.get_grid(),
                    filename
                );
            }

            ++snapshots_written;
        }

        // The lockdown decision affects the following day.
        simulation.update_lockdown(stats);
    }

    // Include completion of all background writes in elapsed time.
    if (manager) {
        manager->wait_for_all();
        failed_writes = manager->failed_writes();
    }

    const auto end_time = std::chrono::steady_clock::now();

    if (failed_writes != 0) {
        throw std::runtime_error(
            "D5 encountered one or more failed snapshot writes"
        );
    }

    const std::chrono::duration<double> elapsed =
        end_time - start_time;

    return elapsed.count();
}

inline int run_d5_benchmark(const Config& config) {
    const std::vector<std::size_t> intervals = {5, 10};
    const std::vector<std::size_t> latencies = {0, 20, 100};
    const std::vector<std::size_t> queue_limits = {1, 2, 4};

    const std::string filename =
        "results/csv/part_d5_snapshot_io.csv";

    std::filesystem::create_directories("results/csv");
    std::filesystem::create_directories("results/snapshots_d5");

    std::ofstream output(filename);

    if (!output) {
        throw std::runtime_error(
            "Could not open D5 benchmark CSV"
        );
    }

    output
        << "mode,snapshot_interval,io_latency_ms,"
        << "max_pending_writes,repeat,snapshots_written,"
        << "failed_writes,elapsed_seconds\n";

    std::cout << "\nPart D5: Hiding Snapshot I/O Time\n";
    std::cout << "Grid size: 300 x 300\n";
    std::cout << "Simulation days: 100\n";
    std::cout << "Repetitions per configuration: "
              << benchmark_repetitions << '\n';
    std::cout
        << "Timing includes snapshot writing and the final "
        << "asynchronous wait.\n";
    std::cout
        << "Grid initialization and output-directory setup "
        << "are excluded.\n\n";

    std::cout << std::fixed << std::setprecision(6);

    auto run_configuration = [&](const std::string& mode,
                                 std::size_t interval,
                                 std::size_t latency,
                                 std::size_t queue_limit) {
        std::cout
            << "Mode: " << mode
            << " | K: " << interval
            << " | I/O latency: " << latency << " ms";

        if (mode == "async") {
            std::cout << " | Q: " << queue_limit;
        }

        std::cout << '\n';

        for (std::size_t repeat = 1;
             repeat <= benchmark_repetitions;
             ++repeat) {
            std::size_t snapshots_written = 0;
            std::size_t failed_writes = 0;

            const double elapsed = run_d5_measurement(
                config,
                mode,
                interval,
                latency,
                queue_limit,
                snapshots_written,
                failed_writes
            );

            output
                << mode << ','
                << interval << ','
                << latency << ','
                << queue_limit << ','
                << repeat << ','
                << snapshots_written << ','
                << failed_writes << ','
                << std::fixed << std::setprecision(6)
                << elapsed << '\n';

            output.flush();

            std::cout
                << "  Repeat " << repeat
                << " | " << elapsed
                << " seconds | Snapshots: "
                << snapshots_written << '\n';
        }

        std::cout << '\n';
    };

    // Baseline: five simulations without snapshots.
    run_configuration("none", 0, 0, 0);

    // Blocking snapshots: two intervals and three I/O delays.
    for (const std::size_t interval : intervals) {
        for (const std::size_t latency : latencies) {
            run_configuration(
                "blocking",
                interval,
                latency,
                0
            );
        }
    }

    // Async snapshots: also compare three queue limits.
    for (const std::size_t interval : intervals) {
        for (const std::size_t latency : latencies) {
            for (const std::size_t queue_limit : queue_limits) {
                run_configuration(
                    "async",
                    interval,
                    latency,
                    queue_limit
                );
            }
        }
    }

    std::cout << "D5 benchmark completed.\n";
    std::cout << "CSV saved to: " << filename << '\n';
    std::cout
        << "Snapshot images saved under: results/snapshots_d5/\n";

    return 0;
}

#endif
