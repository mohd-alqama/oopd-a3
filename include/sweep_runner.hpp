
#ifndef SWEEP_RUNNER_HPP
#define SWEEP_RUNNER_HPP

#include "config.hpp"
#include "grid.hpp"
#include "initialization.hpp"
#include "simulation.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <future>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <thread>
#include <utility>
#include <vector>

struct SweepTask {
    double beta;
    double vaccination;
    std::uint64_t seed;
    std::size_t run_id;
};

struct SweepResult {
    std::size_t run_id = 0;
    double beta = 0.0;
    double vaccination = 0.0;
    std::uint64_t seed = 0;

    double peak_infected_fraction = 0.0;
    std::size_t peak_day = 0;

    std::size_t total_infected = 0;
    std::size_t total_deaths = 0;
    std::size_t days_simulated = 0;
};

// Parse a comma-separated list of probability values.
inline std::vector<double> parse_sweep_double_list(
    const std::string& text,
    const std::string& option_name
) {
    std::vector<double> values;
    std::stringstream stream(text);
    std::string item;

    while (std::getline(stream, item, ',')) {
        if (item.empty()) {
            throw std::invalid_argument(
                "Empty value in " + option_name
            );
        }

        std::size_t parsed = 0;
        double value = std::stod(item, &parsed);

        if (parsed != item.size() || !std::isfinite(value)) {
            throw std::invalid_argument(
                "Invalid value in " + option_name + ": " + item
            );
        }

        if (value < 0.0 || value > 1.0) {
            throw std::invalid_argument(
                option_name + " values must be between 0 and 1"
            );
        }

        values.push_back(value);
    }

    if (values.empty()) {
        throw std::invalid_argument(
            option_name + " must contain at least one value"
        );
    }

    return values;
}

// Parse a comma-separated list of random seeds.
inline std::vector<std::uint64_t> parse_sweep_seed_list(
    const std::string& text
) {
    std::vector<std::uint64_t> values;
    std::stringstream stream(text);
    std::string item;

    while (std::getline(stream, item, ',')) {
        if (item.empty() || item.front() == '-') {
            throw std::invalid_argument(
                "Invalid value in --sweep-seeds: " + item
            );
        }

        std::size_t parsed = 0;
        unsigned long long value = std::stoull(item, &parsed);

        if (parsed != item.size()) {
            throw std::invalid_argument(
                "Invalid seed value: " + item
            );
        }

        values.push_back(static_cast<std::uint64_t>(value));
    }

    if (values.empty()) {
        throw std::invalid_argument(
            "--sweep-seeds must contain at least one value"
        );
    }

    return values;
}

// Execute one independent simulation.
inline SweepResult run_sweep_task(
    const Config& config,
    const SweepTask& task
) {
    Grid initial_grid(config.size);

    Initialization::initialize(
        initial_grid,
        task.vaccination,
        config.initial_infected,
        task.seed
    );

    Simulation simulation(
        initial_grid,
        task.seed,
        config.infectious_days,
        config.mu,
        task.beta,
        config.mask_factor,
        config.lockdown_factor,
        config.lockdown_on,
        config.lockdown_off
    );

    SweepResult result;

    result.run_id = task.run_id;
    result.beta = task.beta;
    result.vaccination = task.vaccination;
    result.seed = task.seed;

    const double population =
        static_cast<double>(config.size) *
        static_cast<double>(config.size);

    Statistics statistics = simulation.get_statistics();

    // Include the initial population when calculating the peak.
    result.peak_infected_fraction =
        static_cast<double>(statistics.infected) / population;

    result.peak_day = 0;

    // Simulate each day using the existing sequential update.
    for (std::size_t day = 1; day <= config.days; ++day) {
        const double beta_eff = simulation.effective_beta();

        statistics = simulation.simulate_day(day, beta_eff);

        result.days_simulated = day;

        const double infected_fraction =
            static_cast<double>(statistics.infected) / population;

        if (infected_fraction > result.peak_infected_fraction) {
            result.peak_infected_fraction = infected_fraction;
            result.peak_day = day;
        }

        // Update lockdown for the following day.
        simulation.update_lockdown(statistics);

        // Stop early if nobody remains infected.
        if (!config.fixed_days && statistics.infected == 0) {
            break;
        }
    }

    // Everyone who is infected, recovered, or dead
    // has been infected at some point during the run.
    result.total_infected =
        statistics.infected +
        statistics.recovered +
        statistics.dead;

    result.total_deaths = statistics.dead;

    return result;
}

// Write one completed result to the CSV file.
inline void write_sweep_result(
    std::ofstream& output,
    const SweepResult& result
) {
    output
        << result.run_id << ','
        << result.beta << ','
        << result.vaccination << ','
        << result.seed << ','
        << result.peak_infected_fraction << ','
        << result.peak_day << ','
        << result.total_infected << ','
        << result.total_deaths << ','
        << result.days_simulated
        << '\n';

    // Flush so each completed run is saved immediately.
    output.flush();

    if (!output) {
        throw std::runtime_error(
            "Failed to write sweep result to CSV"
        );
    }
}

// Run all independent parameter combinations.
inline int run_parameter_sweep(const Config& config) {

    // Parse the requested parameter values.
    const std::vector<double> betas =
        parse_sweep_double_list(
            config.sweep_betas,
            "--sweep-betas"
        );

    const std::vector<double> vaccinations =
        parse_sweep_double_list(
            config.sweep_vaccinations,
            "--sweep-vaccinations"
        );

    const std::vector<std::uint64_t> seeds =
        parse_sweep_seed_list(config.sweep_seeds);

    // Generate every combination of beta, vaccination and seed.
    std::vector<SweepTask> tasks;

    std::size_t run_id = 1;

    for (double beta : betas) {
        for (double vaccination : vaccinations) {
            for (std::uint64_t seed : seeds) {
                tasks.push_back({
                    beta,
                    vaccination,
                    seed,
                    run_id++
                });
            }
        }
    }

    // Validate the initial population.
    const std::size_t population =
        config.size * config.size;

    if (config.initial_infected > population) {
        throw std::invalid_argument(
            "Initial infected count exceeds the grid population"
        );
    }

    // Ensure vaccination leaves enough cells for initial infections.
    for (double vaccination : vaccinations) {
        const std::size_t vaccinated_count =
            static_cast<std::size_t>(
                vaccination * static_cast<double>(population)
            );

        if (vaccinated_count + config.initial_infected > population) {
            throw std::invalid_argument(
                "Vaccination leaves too few cells for initial infections"
            );
        }
    }

    // Create the output CSV file.
    std::ofstream output(config.sweep_output);

    if (!output) {
        throw std::runtime_error(
            "Could not open sweep CSV: " + config.sweep_output
        );
    }

    output
        << "run_id,beta,vaccination,seed,"
        << "peak_infected_fraction,peak_day,"
        << "total_infected,total_deaths,days_simulated\n";

    output << std::setprecision(10);

    using Clock = std::chrono::steady_clock;

    const auto start_time = Clock::now();

    const bool has_time_limit =
        config.time_limit_seconds > 0;

    const auto deadline =
        start_time +
        std::chrono::seconds(config.time_limit_seconds);

    // Each active run has a future containing its result.
    struct ActiveRun {
        std::size_t run_id;
        std::future<SweepResult> future;
    };

    std::vector<ActiveRun> active_runs;

    std::size_t next_task = 0;
    std::size_t completed = 0;
    std::size_t failed = 0;

    std::cout << "Part C2: Parameter Sweep\n";
    std::cout << "Total runs: " << tasks.size() << '\n';
    std::cout << "Maximum concurrent runs: "
              << config.max_concurrent_runs << '\n';
    std::cout << "Time limit: "
              << config.time_limit_seconds << " seconds\n";
    std::cout << "Results file: "
              << config.sweep_output << "\n\n";

    // Continue while there are tasks to launch or active runs to finish.
    while (next_task < tasks.size() || !active_runs.empty()) {

        // Launch new runs while capacity and time are available.
        while (next_task < tasks.size() &&
               active_runs.size() < config.max_concurrent_runs &&
               (!has_time_limit || Clock::now() < deadline)) {

            const SweepTask task = tasks[next_task];

            active_runs.push_back({
                task.run_id,
                std::async(
                    std::launch::async,
                    [config, task]() {
                        return run_sweep_task(config, task);
                    }
                )
            });

            ++next_task;
        }

        // Check which runs have finished.
        bool found_completed_run = false;

        for (std::size_t i = 0; i < active_runs.size();) {

            if (active_runs[i].future.wait_for(
                    std::chrono::milliseconds(0)
                ) == std::future_status::ready) {

                found_completed_run = true;

                try {
                    SweepResult result =
                        active_runs[i].future.get();

                    // Save results immediately in completion order.
                    write_sweep_result(output, result);

                    ++completed;

                    std::cout
                        << "Completed run " << result.run_id
                        << " | Beta: " << result.beta
                        << " | Vaccination: " << result.vaccination
                        << " | Seed: " << result.seed
                        << " | Progress: "
                        << completed + failed
                        << "/" << tasks.size()
                        << '\n';
                }
                catch (const std::exception& error) {
                    ++failed;

                    std::cerr
                        << "Run " << active_runs[i].run_id
                        << " failed: " << error.what()
                        << '\n';
                }

                // Remove the completed future.
                active_runs.erase(active_runs.begin() + i);
            }
            else {
                ++i;
            }
        }

        // TIME-LIMIT FIX:
        // If the deadline has passed and no runs remain active,
        // stop instead of looping forever over unstarted tasks.
        if (has_time_limit &&
            Clock::now() >= deadline &&
            active_runs.empty() &&
            next_task < tasks.size()) {
            break;
        }

        // Briefly wait before checking again if nothing completed.
        if (!found_completed_run && !active_runs.empty()) {
            std::this_thread::sleep_for(
                std::chrono::milliseconds(5)
            );
        }

        // Once the deadline passes, no new tasks are launched.
        // Already-running tasks are allowed to finish.
    }

    output.close();

    // Runs that were never started are reported as missing.
    const std::size_t missing =
        tasks.size() - completed - failed;

    const auto elapsed =
        std::chrono::duration<double>(
            Clock::now() - start_time
        ).count();

    std::cout << "\nParameter sweep finished.\n";
    std::cout << "Completed successfully: "
              << completed << '\n';
    std::cout << "Failed: " << failed << '\n';
    std::cout << "Not started (missing): "
              << missing << '\n';
    std::cout << "Elapsed time: "
              << elapsed << " seconds\n";
    std::cout << "Results saved to: "
              << config.sweep_output << '\n';

    return failed == 0 ? 0 : 1;
}

#endif
