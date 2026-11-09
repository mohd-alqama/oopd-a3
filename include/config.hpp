
#ifndef CONFIG_HPP
#define CONFIG_HPP

#include <cstddef>
#include <cstdint>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>

struct Config {
    // Population and simulation
    std::size_t grid_size = 1000;
    std::size_t max_days = 200;
    bool fixed_days = false;
    std::uint64_t seed = 42;

    // Disease parameters
    double beta = 0.08;
    std::size_t infectious_days = 7;
    double mortality = 0.01;
    std::size_t initially_infected = 10;
    double vaccination = 0.0;

    // Interventions
    double mask = 1.0;
    double lockdown_factor = 0.3;
    double lockdown_on = 0.02;
    double lockdown_off = 0.005;

    // Parallel settings (used in later parts)
    std::size_t threads = 1;
    std::size_t chunks = 1;

    // Snapshot settings (used in Part C)
    std::size_t snapshot_every = 0;
    std::string snapshot_mode = "blocking";

    // Output
    std::string output = "results/csv/part_a.csv";

    bool show_help = false;
};

inline void print_help() {
    std::cout
        << "Pandemic Simulation - Part A\n\n"
        << "Usage: ./build/pandemic [options]\n\n"
        << "Population and simulation:\n"
        << "  --size N                 Grid size (default: 1000)\n"
        << "  --days N                 Maximum days (default: 200)\n"
        << "  --fixed-days             Run all requested days, even if infection ends\n"
        << "  --seed N                 Random seed (default: 42)\n\n"
        << "Disease parameters:\n"
        << "  --beta X                 Transmission probability (default: 0.08)\n"
        << "  --infectious-days N      Infectious duration (default: 7)\n"
        << "  --mortality X            Mortality probability (default: 0.01)\n"
        << "  --initial-infected N     Initially infected (default: 10)\n"
        << "  --vaccination X          Vaccinated fraction (default: 0)\n\n"
        << "Interventions:\n"
        << "  --mask X                 Mask factor (default: 1)\n"
        << "  --lockdown-factor X      Lockdown factor (default: 0.3)\n"
        << "  --lockdown-on X          Activation threshold (default: 0.02)\n"
        << "  --lockdown-off X         Release threshold (default: 0.005)\n\n"
        << "Parallel settings:\n"
        << "  --threads N              Number of threads (default: 1)\n"
        << "  --chunks N               Number of chunks (default: 1)\n\n"
        << "Snapshot settings:\n"
        << "  --snapshot-every N       Save interval (default: 0 = disabled)\n"
        << "  --snapshot-mode MODE     blocking or async (default: blocking)\n\n"
        << "Output:\n"
        << "  --output FILE            CSV output path\n"
        << "  --help                   Display this help\n";
}

inline Config parse_arguments(int argc, char* argv[]) {
    Config config;

    auto require_value = [&](int& i) -> std::string {
        if (i + 1 >= argc) {
            throw std::invalid_argument(
                std::string("Missing value for ") + argv[i]
            );
        }
        return argv[++i];
    };

    for (int i = 1; i < argc; ++i) {
        const std::string option = argv[i];

        if (option == "--help") {
            config.show_help = true;
        }
        else if (option == "--fixed-days") {
            config.fixed_days = true;
        }
        else if (option == "--size") {
            config.grid_size = std::stoull(require_value(i));
        }
        else if (option == "--days") {
            config.max_days = std::stoull(require_value(i));
        }
        else if (option == "--seed") {
            config.seed = std::stoull(require_value(i));
        }
        else if (option == "--beta") {
            config.beta = std::stod(require_value(i));
        }
        else if (option == "--infectious-days") {
            config.infectious_days = std::stoull(require_value(i));
        }
        else if (option == "--mortality") {
            config.mortality = std::stod(require_value(i));
        }
        else if (option == "--initial-infected") {
            config.initially_infected = std::stoull(require_value(i));
        }
        else if (option == "--vaccination") {
            config.vaccination = std::stod(require_value(i));
        }
        else if (option == "--mask") {
            config.mask = std::stod(require_value(i));
        }
        else if (option == "--lockdown-factor") {
            config.lockdown_factor = std::stod(require_value(i));
        }
        else if (option == "--lockdown-on") {
            config.lockdown_on = std::stod(require_value(i));
        }
        else if (option == "--lockdown-off") {
            config.lockdown_off = std::stod(require_value(i));
        }
        else if (option == "--threads") {
            config.threads = std::stoull(require_value(i));
        }
        else if (option == "--chunks") {
            config.chunks = std::stoull(require_value(i));
        }
        else if (option == "--snapshot-every") {
            config.snapshot_every = std::stoull(require_value(i));
        }
        else if (option == "--snapshot-mode") {
            config.snapshot_mode = require_value(i);
        }
        else if (option == "--output") {
            config.output = require_value(i);
        }
        else {
            throw std::invalid_argument(
                "Unknown option: " + option
            );
        }
    }

    // Basic validation.
    if (config.grid_size == 0) {
        throw std::invalid_argument(
            "Grid size must be greater than zero"
        );
    }

    if (config.infectious_days == 0) {
        throw std::invalid_argument(
            "Infectious duration must be greater than zero"
        );
    }

    if (config.threads == 0 || config.chunks == 0) {
        throw std::invalid_argument(
            "Threads and chunks must be greater than zero"
        );
    }

    if (config.snapshot_mode != "blocking" &&
        config.snapshot_mode != "async") {
        throw std::invalid_argument(
            "Snapshot mode must be blocking or async"
        );
    }

    if (config.beta < 0.0 || config.beta > 1.0 ||
        config.mortality < 0.0 || config.mortality > 1.0 ||
        config.vaccination < 0.0 || config.vaccination > 1.0 ||
        config.mask <= 0.0 || config.mask > 1.0 ||
        config.lockdown_factor < 0.0 ||
        config.lockdown_factor > 1.0) {
        throw std::invalid_argument(
            "Invalid probability or factor"
        );
    }

    if (config.lockdown_on < 0.0 ||
        config.lockdown_on > 1.0 ||
        config.lockdown_off < 0.0 ||
        config.lockdown_off > 1.0 ||
        config.lockdown_off >= config.lockdown_on) {
        throw std::invalid_argument(
            "Invalid lockdown thresholds"
        );
    }

    // Prevent overflow when calculating the population.
    if (config.grid_size >
        std::numeric_limits<std::size_t>::max() / config.grid_size) {
        throw std::invalid_argument("Grid size is too large");
    }

    const std::size_t population =
        config.grid_size * config.grid_size;

    if (config.initially_infected > population) {
        throw std::invalid_argument(
            "Initially infected exceeds population"
        );
    }

    const std::size_t vaccinated_count =
        static_cast<std::size_t>(
            config.vaccination * population
        );

    if (config.initially_infected >
        population - vaccinated_count) {
        throw std::invalid_argument(
            "Not enough susceptible people after vaccination"
        );
    }

    return config;
}

#endif
