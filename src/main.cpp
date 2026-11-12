
#include "config.hpp"
#include "initialization.hpp"
#include "simulation.hpp"
#include "csv_writer.hpp"
#include "thread_pool.hpp"
#include "snapshot_writer.hpp"
#include "snapshot_manager.hpp"
#include "sweep_runner.hpp"
#include "benchmark_runner.hpp"
#include "epidemiology_runner.hpp"

#include <exception>
#include <filesystem>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>

int main(int argc, char* argv[]) {
    try {
        // Step 1: Read command-line arguments.
        Config config = parse_arguments(argc, argv);

        // Display help if requested.
        if (config.help) {
            print_help();
            return 0;
        }

        // Part C2: Run independent parameter sweep when requested.
        if (config.sweep) {
            return run_parameter_sweep(config);
        }

        // Part D1: Run the strong-scaling benchmark.
        if (config.benchmark) {
            return run_performance_benchmark(config);
        }

        // Part D2: Run the weak-scaling benchmark.
        if (config.weak_scaling) {
            return run_weak_scaling_benchmark(config);
        }

        // Part D3: Run chunking and partitioning benchmarks.
        if (config.d3_benchmark) {
            return run_d3_benchmark(config);
        }

        // Part D4: Run parallelism-within-runs versus across-runs.
        if (config.d4_benchmark) {
            return run_d4_benchmark(config);
        }

        // Part D5: Run the snapshot I/O benchmark.
        if (config.d5_benchmark) {
            return run_d5_benchmark(config);
        }

        // Part E1: Run the default epidemiology experiment.
        if (config.e1_experiment) {
            return run_e1_experiment();
        }

        // Part E2: Run the infection probability experiment.
        if (config.e2_experiment) {
            return run_e2_experiment();
        }

        // Part E3: Run the vaccination experiment.
        if (config.e3_experiment) {
            return run_e3_experiment();
        }

        // Part E4: Run the masks and lockdown experiment.
        if (config.e4_experiment) {
            return run_e4_experiment();
        }

        // Part E5: Run the standard SIR comparison.
        if (config.e5_experiment) {
            return run_e5_experiment();
        }

        // Step 2: Create and initialize the grid.
        Grid initial_grid(config.size);

        Initialization::initialize(
            initial_grid,
            config.vaccination_rate,
            config.initial_infected,
            config.seed
        );

        // Step 3: Create the simulation.
        Simulation simulation(
            initial_grid,
            config.seed,
            config.infectious_days,
            config.mu,
            config.beta,
            config.mask_factor,
            config.lockdown_factor,
            config.lockdown_on,
            config.lockdown_off
        );

        // Step 4: Create a thread pool only when requested.
        std::unique_ptr<ThreadPool> pool;

        if (config.mode == "thread-pool") {
            pool = std::make_unique<ThreadPool>(config.threads);
        }

        // Step 5: Prepare snapshot output directory.
        std::unique_ptr<SnapshotManager> snapshot_manager;

        if (config.snapshot_every > 0) {
            std::filesystem::create_directories(
                config.snapshot_dir
            );

            if (config.snapshot_mode == "async") {
                snapshot_manager = std::make_unique<SnapshotManager>(
                    config.max_pending_writes,
                    config.io_latency_ms
                );
            }
        }

        // Step 6: Open the CSV output file.
        CSVWriter csv(config.output);

        std::cout << "Pandemic Simulation Started\n";
        std::cout << "Grid size: " << config.size
                  << " x " << config.size << '\n';
        std::cout << "Maximum days: " << config.days << '\n';
        std::cout << "Random seed: " << config.seed << '\n';
        std::cout << "Mode: " << config.mode << '\n';

        if (config.mode == "thread-per-day") {
            std::cout << "Row-strip chunks: "
                      << config.chunks << '\n';
        }
        else if (config.mode == "thread-blocks") {
            std::cout << "Block divisions: "
                      << config.chunks << " x "
                      << config.chunks << '\n';

            std::cout << "Total block threads: "
                      << config.chunks * config.chunks << '\n';
        }
        else if (config.mode == "thread-interleaved") {
            std::cout << "Interleaved row threads: "
                      << config.chunks << '\n';
        }
        else if (config.mode == "thread-pool") {
            std::cout << "Pool worker threads: "
                      << config.threads << '\n';

            std::cout << "Number of chunks: "
                      << config.chunks << '\n';

            std::cout << "Partition strategy: "
                      << config.strategy << '\n';
        }

        std::cout << "Output file: " << config.output << '\n';

        if (config.snapshot_every > 0) {
            std::cout << "Snapshot interval: every "
                      << config.snapshot_every << " days\n";

            std::cout << "Snapshot mode: "
                      << config.snapshot_mode << '\n';

            std::cout << "Snapshot directory: "
                      << config.snapshot_dir << '\n';

            std::cout << "Maximum pending writes: "
                      << config.max_pending_writes << '\n';

            std::cout << "I/O latency: "
                      << config.io_latency_ms << " ms\n";
        }

        std::cout << '\n';

        // Step 7: Record the initial population (Day 0).
        Statistics statistics = simulation.get_statistics();

        csv.write_day(
            0,
            statistics,
            simulation.effective_beta(),
            simulation.get_grid()
        );

        std::cout << "Day 0"
                  << " | S: " << statistics.susceptible
                  << " | I: " << statistics.infected
                  << " | R: " << statistics.recovered
                  << " | V: " << statistics.vaccinated
                  << " | D: " << statistics.dead
                  << '\n';

        // Step 8: Simulate each day.
        for (std::size_t day = 1; day <= config.days; ++day) {
            const double beta_eff = simulation.effective_beta();

            if (config.mode == "thread-per-day") {
                statistics = simulation.simulate_day_threaded(
                    day,
                    beta_eff,
                    config.chunks
                );
            }
            else if (config.mode == "thread-blocks") {
                statistics = simulation.simulate_day_blocked(
                    day,
                    beta_eff,
                    config.chunks
                );
            }
            else if (config.mode == "thread-interleaved") {
                statistics = simulation.simulate_day_interleaved(
                    day,
                    beta_eff,
                    config.chunks
                );
            }
            else if (config.mode == "thread-pool") {
                statistics = simulation.simulate_day_pool(
                    day,
                    beta_eff,
                    config.chunks,
                    *pool,
                    config.strategy
                );
            }
            else {
                statistics = simulation.simulate_day(
                    day,
                    beta_eff
                );
            }

            // Record today's results.
            csv.write_day(
                day,
                statistics,
                beta_eff,
                simulation.get_grid()
            );

            std::cout << "Day " << day
                      << " | S: " << statistics.susceptible
                      << " | I: " << statistics.infected
                      << " | R: " << statistics.recovered
                      << " | V: " << statistics.vaccinated
                      << " | D: " << statistics.dead
                      << '\n';

            // Part C1: Save a snapshot every K days.
            if (config.snapshot_every > 0 &&
                day % config.snapshot_every == 0) {

                const std::string filename =
                    config.snapshot_dir +
                    "/snapshot_day_" +
                    std::to_string(day) +
                    ".ppm";

                if (config.snapshot_mode == "blocking") {
                    SnapshotWriter::write_ppm(
                        simulation.get_grid(),
                        filename,
                        config.io_latency_ms
                    );

                    std::cout << "Snapshot saved: "
                              << filename << '\n';
                }
                else {
                    snapshot_manager->submit(
                        simulation.get_grid(),
                        filename
                    );
                }
            }

            // Update lockdown for the next day.
            simulation.update_lockdown(statistics);

            // Stop early if the infection has disappeared.
            if (!config.fixed_days && statistics.infected == 0) {
                std::cout
                    << "\nSimulation stopped early: "
                    << "no infected people remain.\n";

                break;
            }
        }

        // Step 9: Wait for all asynchronous snapshot writes.
        if (snapshot_manager) {
            std::cout << "\nWaiting for pending snapshot writes...\n";

            snapshot_manager->wait_for_all();

            std::cout << "Asynchronous snapshot writes completed.\n";

            if (snapshot_manager->failed_writes() > 0) {
                std::cerr
                    << "Warning: "
                    << snapshot_manager->failed_writes()
                    << " snapshot write(s) failed.\n";
            }
            else {
                std::cout << "All snapshots were written successfully.\n";
            }
        }

        std::cout << "\nSimulation completed.\n";
        std::cout << "CSV saved to: " << config.output << '\n';

        if (config.snapshot_every > 0) {
            std::cout << "Snapshots saved in: "
                      << config.snapshot_dir << '\n';
        }

        return 0;
    }
    catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << '\n';
        return 1;
    }
}
