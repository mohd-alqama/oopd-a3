
#include "config.hpp"
#include "initialization.hpp"
#include "simulation.hpp"
#include "csv_writer.hpp"
#include "thread_pool.hpp"

#include <exception>
#include <iostream>
#include <memory>
#include <stdexcept>

int main(int argc, char* argv[]) {
    try {
        Config config = parse_arguments(argc, argv);

        if (config.help) {
            print_help();
            return 0;
        }

        // Step 1: Create and initialize the grid.
        Grid initial_grid(config.size);

        Initialization::initialize(
            initial_grid,
            config.vaccination_rate,
            config.initial_infected,
            config.seed
        );

        // Step 2: Create the simulation.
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

        // Step 3: Create a thread pool only when requested.
        std::unique_ptr<ThreadPool> pool;

        if (config.mode == "thread-pool") {
            pool = std::make_unique<ThreadPool>(config.threads);
        }

        // Step 4: Open the CSV output file.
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

        std::cout << "Output file: " << config.output << "\n\n";

        // Step 5: Record the initial population (Day 0).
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

        // Step 6: Simulate each day.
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

        std::cout << "\nSimulation completed.\n";
        std::cout << "CSV saved to: " << config.output << '\n';

        return 0;
    }
    catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << '\n';
        return 1;
    }
}
