
#ifndef BENCHMARK_RUNNER_HPP
#define BENCHMARK_RUNNER_HPP

#include "config.hpp"
#include "grid.hpp"
#include "initialization.hpp"
#include "simulation.hpp"
#include "thread_pool.hpp"

#include <chrono>
#include <cstddef>
#include <iomanip>
#include <iostream>
#include <utility>

inline int run_performance_benchmark(const Config& config) {
    // Part D1 uses a fixed strong-scaling workload.
    constexpr std::size_t benchmark_size = 4000;
    constexpr std::size_t benchmark_days = 200;

    std::cout << "Part D1: Strong Scaling Benchmark\n";
    std::cout << "Grid size: " << benchmark_size
              << " x " << benchmark_size << '\n';
    std::cout << "Simulation days: " << benchmark_days << '\n';
    std::cout << "Worker threads: " << config.threads << '\n';
    std::cout << "Partition strategy: row-strips\n";

    // Initialise the grid before timing.
    Grid initial_grid(benchmark_size);

    Initialization::initialize(
        initial_grid,
        config.vaccination_rate,
        config.initial_infected,
        config.seed
    );

    // Create the simulation before timing.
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

    // Create the persistent thread pool before timing.
    ThreadPool pool(config.threads);

    // Use one row-strip task per worker.
    const std::size_t chunks = config.threads;

    Statistics statistics;

    // Start timing only the simulation loop.
    const auto start_time = std::chrono::steady_clock::now();

    for (std::size_t day = 1; day <= benchmark_days; ++day) {
        const double beta_eff = simulation.effective_beta();

        statistics = simulation.simulate_day_pool(
            day,
            beta_eff,
            chunks,
            pool,
            "row-strips"
        );

        // Update lockdown for the next day.
        simulation.update_lockdown(statistics);
    }

    const auto end_time = std::chrono::steady_clock::now();

    const std::chrono::duration<double> elapsed =
        end_time - start_time;

    // Report results after timing has finished.
    std::cout << std::fixed << std::setprecision(6);
    std::cout << "\nBenchmark completed.\n";
    std::cout << "Elapsed time: " << elapsed.count()
              << " seconds\n";
    std::cout << "Final infected: " << statistics.infected << '\n';
    std::cout << "Final recovered: " << statistics.recovered << '\n';
    std::cout << "Final deaths: " << statistics.dead << '\n';

    return 0;
}

#endif
