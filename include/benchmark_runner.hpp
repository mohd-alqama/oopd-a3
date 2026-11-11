
#ifndef BENCHMARK_RUNNER_HPP
#define BENCHMARK_RUNNER_HPP

#include "config.hpp"
#include "grid.hpp"
#include "initialization.hpp"
#include "simulation.hpp"
#include "thread_pool.hpp"

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

// ============================================================
// Shared benchmark helpers
// ============================================================

inline constexpr std::size_t benchmark_repetitions = 5;
inline constexpr std::size_t benchmark_days = 200;
inline constexpr std::size_t benchmark_workers = 6;

inline void prepare_benchmark_directories() {
    // CSV output directory is expected to exist in this project.
    // The benchmark scripts will create it when necessary.
}

inline double run_d3_timed_simulation(
    const Config& config,
    std::size_t grid_size,
    const std::string& model,
    std::size_t chunks,
    const std::string& strategy
) {
    // Initialise a fresh grid for every repetition.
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

    // Create the persistent pool before timing.
    std::unique_ptr<ThreadPool> owned_pool;

    if (model == "thread-pool") {
        owned_pool = std::make_unique<ThreadPool>(benchmark_workers);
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
            throw std::invalid_argument("Unknown D3 benchmark model");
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
    std::cout << "Simulation days: " << benchmark_days_d1 << '\n';
    std::cout << "Worker threads: " << config.threads << '\n';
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
    std::cout << "Final infected: " << statistics.infected << '\n';
    std::cout << "Final recovered: " << statistics.recovered << '\n';
    std::cout << "Final deaths: " << statistics.dead << '\n';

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
    std::cout << "Cells per worker: " << std::fixed
              << std::setprecision(0)
              << cells_per_worker << '\n';
    std::cout << "Simulation days: " << weak_benchmark_days << '\n';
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
    std::cout << "Final infected: " << statistics.infected << '\n';
    std::cout << "Final recovered: " << statistics.recovered << '\n';
    std::cout << "Final deaths: " << statistics.dead << '\n';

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

#endif
