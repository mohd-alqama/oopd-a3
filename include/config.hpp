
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

    // CSV output.
    std::string output = "results.csv";

    // Part C1: Snapshot settings.
    std::size_t snapshot_every = 0;
    std::string snapshot_mode = "blocking";
    std::string snapshot_dir = "results/snapshots";
    std::size_t max_pending_writes = 2;
    std::size_t io_latency_ms = 0;

    // Part C2: Independent parameter sweep settings.
    bool sweep = false;
    std::string sweep_betas = "0.04,0.08,0.12";
    std::string sweep_vaccinations = "0.0,0.2,0.4";
    std::string sweep_seeds = "42,43,44";
    std::size_t max_concurrent_runs = 2;
    std::size_t time_limit_seconds = 0;
    std::string sweep_output = "results/csv/part_c2_sweep.csv";

    // Part D1: Strong-scaling benchmark mode.
    bool benchmark = false;

    // Part D2: Weak-scaling benchmark mode.
    bool weak_scaling = false;

    // Part D3: Chunking and partitioning benchmark mode.
    bool d3_benchmark = false;
    std::string d3_experiment = "chunks";

    // Part D4: Parallelism within a run versus across runs.
    bool d4_benchmark = false;

    // Part D5: Snapshot I/O performance benchmark.
    bool d5_benchmark = false;

    // Part E1: Epidemiology experiment.
    bool e1_experiment = false;

    // Part E2: Infection probability experiment.
    bool e2_experiment = false;

    // Part E3: Vaccination experiment.
    bool e3_experiment = false;

    // Part E4: Masks and lockdown experiment.
    bool e4_experiment = false;

    // Part E5: Standard SIR comparison.
    bool e5_experiment = false;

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
        << "\n"
        << "Part C1: Snapshot Options:\n"
        << "  --snapshot-every K       Save a snapshot every K days (0 disables)\n"
        << "  --snapshot-mode MODE     blocking or async\n"
        << "  --snapshot-dir DIR       Directory for snapshot images\n"
        << "  --max-pending-writes Q   Maximum pending asynchronous writes\n"
        << "  --io-latency MS          Artificial delay per image write\n"
        << "\n"
        << "Part C2: Parameter Sweep Options:\n"
        << "  --sweep                  Run independent parameter sweep\n"
        << "  --sweep-betas LIST       Comma-separated beta values\n"
        << "  --sweep-vaccinations LIST Comma-separated vaccination rates\n"
        << "  --sweep-seeds LIST       Comma-separated random seeds\n"
        << "  --max-concurrent-runs N  Maximum simultaneous simulations\n"
        << "  --time-limit SECONDS     Sweep time limit (0 = unlimited)\n"
        << "  --sweep-output FILE      Sweep results CSV file\n"
        << "\n"
        << "Part D1: Strong Scaling Options:\n"
        << "  --benchmark              Run strong-scaling benchmark\n"
        << "\n"
        << "Part D2: Weak Scaling Options:\n"
        << "  --weak-scaling           Run weak-scaling benchmark\n"
        << "\n"
        << "Part D3: Chunking and Partitioning Options:\n"
        << "  --d3                     Run Part D3 benchmark\n"
        << "  --d3-experiment TYPE     chunks, partitions, or models\n"
        << "\n"
        << "Part D4: Across-Run Parallelism Options:\n"
        << "  --d4                     Run Part D4 benchmark\n"
        << "\n"
        << "Part D5: Snapshot I/O Options:\n"
        << "  --d5                     Run snapshot I/O benchmark\n"
        << "\n"
        << "Part E1: Epidemiology Options:\n"
        << "  --e1                     Run Part E1 epidemiology experiment\n"
        << "\n"
        << "Part E2: Infection Probability Options:\n"
        << "  --e2                     Run Part E2 beta experiment\n"
        << "\n"
        << "Part E3: Vaccination Options:\n"
        << "  --e3                     Run Part E3 vaccination experiment\n"
        << "\n"
        << "Part E4: Masks and Lockdown Options:\n"
        << "  --e4                     Run Part E4 masks and lockdown experiment\n"
        << "\n"
        << "Part E5: Standard SIR Comparison:\n"
        << "  --e5                     Run Part E5 standard SIR comparison\n"
        << "\n"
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

        // Part C1: Snapshot arguments.
        else if (argument == "--snapshot-every") {
            config.snapshot_every = std::stoull(get_value());
        }
        else if (argument == "--snapshot-mode") {
            config.snapshot_mode = get_value();
        }
        else if (argument == "--snapshot-dir") {
            config.snapshot_dir = get_value();
        }
        else if (argument == "--max-pending-writes") {
            config.max_pending_writes = std::stoull(get_value());
        }
        else if (argument == "--io-latency") {
            config.io_latency_ms = std::stoull(get_value());
        }

        // Part C2: Parameter sweep arguments.
        else if (argument == "--sweep") {
            config.sweep = true;
        }
        else if (argument == "--sweep-betas") {
            config.sweep_betas = get_value();
        }
        else if (argument == "--sweep-vaccinations") {
            config.sweep_vaccinations = get_value();
        }
        else if (argument == "--sweep-seeds") {
            config.sweep_seeds = get_value();
        }
        else if (argument == "--max-concurrent-runs") {
            config.max_concurrent_runs = std::stoull(get_value());
        }
        else if (argument == "--time-limit") {
            config.time_limit_seconds = std::stoull(get_value());
        }
        else if (argument == "--sweep-output") {
            config.sweep_output = get_value();
        }

        // Part D1: Strong-scaling benchmark argument.
        else if (argument == "--benchmark") {
            config.benchmark = true;
        }

        // Part D2: Weak-scaling benchmark argument.
        else if (argument == "--weak-scaling") {
            config.weak_scaling = true;
        }

        // Part D3: Chunking and partitioning benchmark arguments.
        else if (argument == "--d3") {
            config.d3_benchmark = true;
        }
        else if (argument == "--d3-experiment") {
            config.d3_experiment = get_value();
        }

        // Part D4: Across-run parallelism benchmark argument.
        else if (argument == "--d4") {
            config.d4_benchmark = true;
        }

        // Part D5: Snapshot I/O benchmark argument.
        else if (argument == "--d5") {
            config.d5_benchmark = true;
        }

        // Part E1: Epidemiology experiment argument.
        else if (argument == "--e1") {
            config.e1_experiment = true;
        }

        // Part E2: Infection probability experiment argument.
        else if (argument == "--e2") {
            config.e2_experiment = true;
        }

        // Part E3: Vaccination experiment argument.
        else if (argument == "--e3") {
            config.e3_experiment = true;
        }

        // Part E4: Masks and lockdown experiment argument.
        else if (argument == "--e4") {
            config.e4_experiment = true;
        }

        // Part E5: Standard SIR comparison argument.
        else if (argument == "--e5") {
            config.e5_experiment = true;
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

    // Part C1: Validate snapshot settings.
    if (config.snapshot_mode != "blocking" &&
        config.snapshot_mode != "async") {
        throw std::invalid_argument(
            "Invalid snapshot mode. Choose blocking or async"
        );
    }

    if (config.snapshot_every > 0 &&
        config.snapshot_mode == "async" &&
        config.max_pending_writes == 0) {
        throw std::invalid_argument(
            "Maximum pending writes must be greater than zero in async mode"
        );
    }

    // Part C2: Validate sweep concurrency.
    if (config.max_concurrent_runs == 0) {
        throw std::invalid_argument(
            "Maximum concurrent runs must be greater than zero"
        );
    }

    // Part D3: Validate experiment selection.
    if (config.d3_experiment != "chunks" &&
        config.d3_experiment != "partitions" &&
        config.d3_experiment != "models") {
        throw std::invalid_argument(
            "Invalid D3 experiment. Choose chunks, partitions, or models"
        );
    }

    return config;
}

#endif
