
#ifndef CONFIG_HPP
#define CONFIG_HPP

#include <cstddef>
#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <string>

struct Config {
    std::size_t size = 100;
    std::size_t days = 30;
    bool fixed_days = false;

    std::uint64_t seed = 42;

    double beta = 0.08;
    double gamma = 0.05;
    double mu = 0.01;
    double vaccination_rate = 0.0;

    std::size_t initial_infected = 10;

    // Parameters required by Simulation.
    std::size_t infectious_days = 5;
    double mask_factor = 1.0;

    // Lockdown is controlled by infected-population thresholds.
    double lockdown_factor = 0.3;
    double lockdown_on = 0.20;
    double lockdown_off = 0.10;

    // Simulation execution settings.
    std::string mode = "sequential";
    std::size_t threads = 1;
    std::size_t chunks = 1;

    // Partitioning strategy used by the thread pool.
    std::string strategy = "row-strips";

    std::string output = "results.csv";

    bool help = false;
};

inline void print_help() {
    std::cout
        << "Pandemic Simulation\n\n"
        << "Options:\n"
        << "  --size N                 Grid size (N x N)\n"
        << "  --days N                 Maximum simulation days\n"
        << "  --fixed-days             Run all requested days\n"
        << "  --seed N                 Random seed\n"
        << "  --beta X                 Infection probability\n"
        << "  --gamma X                Recovery probability (legacy option)\n"
        << "  --mu X                   Mortality probability\n"
        << "  --vaccination X          Vaccination rate (0 to 1)\n"
        << "  --initial-infected N     Initially infected people\n"
        << "  --infectious-days N      Days until recovery or death\n"
        << "  --mask-factor X          Transmission mask factor (0 to 1]\n"
        << "  --lockdown-factor X      Lockdown transmission factor\n"
        << "  --lockdown-on X          Activate lockdown above this fraction\n"
        << "  --lockdown-off X         Deactivate lockdown below this fraction\n"
        << "  --mode MODE              sequential, thread-per-day,\n"
        << "                           thread-blocks, thread-interleaved,\n"
        << "                           or thread-pool\n"
        << "  --threads N              Number of persistent pool workers\n"
        << "  --chunks N               Number of chunks or block divisions\n"
        << "  --strategy STRATEGY      row-strips, blocks, or interleaved\n"
        << "  --output FILE            Output CSV file\n"
        << "  --help                   Show this help message\n";
}

inline Config parse_arguments(int argc, char* argv[]) {
    Config config;

    for (int i = 1; i < argc; ++i) {
        std::string argument = argv[i];

        auto get_value = [&]() -> std::string {
            if (i + 1 >= argc) {
                throw std::invalid_argument(
                    "Missing value for " + argument
                );
            }

            return argv[++i];
        };

        if (argument == "--help") {
            config.help = true;
        }
        else if (argument == "--size") {
            config.size = std::stoull(get_value());
        }
        else if (argument == "--days") {
            config.days = std::stoull(get_value());
        }
        else if (argument == "--fixed-days") {
            config.fixed_days = true;
        }
        else if (argument == "--seed") {
            config.seed = std::stoull(get_value());
        }
        else if (argument == "--beta") {
            config.beta = std::stod(get_value());
        }
        else if (argument == "--gamma") {
            config.gamma = std::stod(get_value());
        }
        else if (argument == "--mu") {
            config.mu = std::stod(get_value());
        }
        else if (argument == "--vaccination") {
            config.vaccination_rate = std::stod(get_value());
        }
        else if (argument == "--initial-infected") {
            config.initial_infected = std::stoull(get_value());
        }
        else if (argument == "--infectious-days") {
            config.infectious_days = std::stoull(get_value());
        }
        else if (argument == "--mask-factor") {
            config.mask_factor = std::stod(get_value());
        }
        else if (argument == "--lockdown-factor") {
            config.lockdown_factor = std::stod(get_value());
        }
        else if (argument == "--lockdown-on") {
            config.lockdown_on = std::stod(get_value());
        }
        else if (argument == "--lockdown-off") {
            config.lockdown_off = std::stod(get_value());
        }
        else if (argument == "--mode") {
            config.mode = get_value();
        }
        else if (argument == "--threads") {
            config.threads = std::stoull(get_value());
        }
        else if (argument == "--chunks") {
            config.chunks = std::stoull(get_value());
        }
        else if (argument == "--strategy") {
            config.strategy = get_value();
        }
        else if (argument == "--output") {
            config.output = get_value();
        }
        else {
            throw std::invalid_argument(
                "Unknown argument: " + argument
            );
        }
    }

    if (config.help) {
        return config;
    }

    if (config.size == 0 || config.days == 0) {
        throw std::invalid_argument(
            "Grid size and simulation days must be greater than zero"
        );
    }

    if (config.threads == 0 || config.chunks == 0) {
        throw std::invalid_argument(
            "Thread count and chunk count must be greater than zero"
        );
    }

    if (config.infectious_days == 0) {
        throw std::invalid_argument(
            "Infectious days must be greater than zero"
        );
    }

    if (config.beta < 0.0 || config.beta > 1.0 ||
        config.mu < 0.0 || config.mu > 1.0 ||
        config.vaccination_rate < 0.0 ||
        config.vaccination_rate > 1.0 ||
        config.mask_factor <= 0.0 || config.mask_factor > 1.0 ||
        config.lockdown_factor < 0.0 ||
        config.lockdown_factor > 1.0 ||
        config.lockdown_on < 0.0 || config.lockdown_on > 1.0 ||
        config.lockdown_off < 0.0 || config.lockdown_off > 1.0) {
        throw std::invalid_argument(
            "Invalid probability, rate, or factor value"
        );
    }

    if (config.lockdown_off >= config.lockdown_on) {
        throw std::invalid_argument(
            "Lockdown-off threshold must be less than lockdown-on threshold"
        );
    }

    if (config.mode != "sequential" &&
        config.mode != "thread-per-day" &&
        config.mode != "thread-blocks" &&
        config.mode != "thread-interleaved" &&
        config.mode != "thread-pool") {
        throw std::invalid_argument(
            "Invalid mode. Choose sequential, thread-per-day, "
            "thread-blocks, thread-interleaved, or thread-pool"
        );
    }

    if (config.strategy != "row-strips" &&
        config.strategy != "blocks" &&
        config.strategy != "interleaved") {
        throw std::invalid_argument(
            "Invalid strategy. Choose row-strips, blocks, or interleaved"
        );
    }

    return config;
}

#endif
