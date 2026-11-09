
#include "config.hpp"
#include "initialization.hpp"
#include "simulation.hpp"
#include "csv_writer.hpp"

#include <cstdint>
#include <exception>
#include <iostream>
#include <utility>

int main(int argc, char* argv[]) {
    try {
        // 1. Read command-line configuration.
        Config config = parse_arguments(argc, argv);

        if (config.show_help) {
            print_help();
            return 0;
        }

        // 2. Create the population grid.
        Grid grid(config.grid_size);

        // 3. Initialise vaccination and infections.
        Initialization::initialize(
            grid,
            config.vaccination,
            config.initially_infected,
            config.seed
        );

        // 4. Create the simulation.
        Simulation simulation(
            std::move(grid),
            config.seed,
            config.infectious_days,
            config.mortality,
            config.beta,
            config.mask,
            config.lockdown_factor,
            config.lockdown_on,
            config.lockdown_off
        );

        // 5. Open the CSV output file.
        CSVWriter csv(config.output);

        std::cout << "Pandemic simulation started.\n";
        std::cout << "Grid size: " << config.grid_size
                  << " x " << config.grid_size << '\n';

        if (config.fixed_days) {
            std::cout << "Fixed-duration mode: enabled\n";
        }

        // 6. Record initial population as Day 0.
        Statistics stats = simulation.get_statistics();

        csv.write_day(
            0,
            stats,
            simulation.effective_beta(),
            simulation.get_grid()
        );

        std::cout << "Day 0"
                  << " S=" << stats.susceptible
                  << " I=" << stats.infected
                  << " R=" << stats.recovered
                  << " V=" << stats.vaccinated
                  << " D=" << stats.dead << '\n';

        // 7. Simulate day by day.
        for (std::uint64_t day = 1;
             day <= config.max_days;
             ++day) {

            // Use the effective beta determined by previous day's totals.
            const double beta_eff = simulation.effective_beta();

            stats = simulation.simulate_day(day, beta_eff);

            // Save the day's statistics and grid checksum.
            csv.write_day(
                day,
                stats,
                beta_eff,
                simulation.get_grid()
            );

            std::cout << "Day " << day
                      << " S=" << stats.susceptible
                      << " I=" << stats.infected
                      << " R=" << stats.recovered
                      << " V=" << stats.vaccinated
                      << " D=" << stats.dead
                      << " beta_eff=" << beta_eff << '\n';

            // Decide whether lockdown applies from tomorrow.
            simulation.update_lockdown(stats);

            // Stop early only when fixed-duration mode is disabled.
            if (stats.infected == 0 && !config.fixed_days) {
                std::cout << "Epidemic ended.\n";
                break;
            }
        }

        std::cout << "\nSimulation completed.\n";
        std::cout << "CSV saved to: " << config.output << '\n';

    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << '\n';
        return 1;
    }

    return 0;
}
