
#ifndef EPIDEMIOLOGY_RUNNER_HPP
#define EPIDEMIOLOGY_RUNNER_HPP

#include "initialization.hpp"
#include "simulation.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

// One day's population statistics for one simulation.
struct E1DailyRecord {
    Statistics statistics;
    double beta_eff = 0.0;
};

// Results from one independent simulation.
struct E1RunResult {
    std::uint64_t seed = 0;
    std::vector<E1DailyRecord> daily_records;
};

// Calculate the mean of a population count across runs.
inline double e1_mean(
    const std::vector<E1RunResult>& runs,
    std::size_t day,
    std::size_t (*get_value)(const Statistics&)
) {
    double total = 0.0;

    for (const E1RunResult& run : runs) {
        const std::size_t record_day =
            std::min(day, run.daily_records.size() - 1);

        total += static_cast<double>(
            get_value(run.daily_records[record_day].statistics)
        );
    }

    return total / static_cast<double>(runs.size());
}

// Calculate population standard deviation across runs.
inline double e1_standard_deviation(
    const std::vector<E1RunResult>& runs,
    std::size_t day,
    std::size_t (*get_value)(const Statistics&),
    double mean
) {
    double squared_difference_total = 0.0;

    for (const E1RunResult& run : runs) {
        const std::size_t record_day =
            std::min(day, run.daily_records.size() - 1);

        const double value = static_cast<double>(
            get_value(run.daily_records[record_day].statistics)
        );

        const double difference = value - mean;

        squared_difference_total += difference * difference;
    }

    return std::sqrt(
        squared_difference_total / static_cast<double>(runs.size())
    );
}

// Accessors for the population compartments.
inline std::size_t e1_get_s(const Statistics& stats) {
    return stats.susceptible;
}

inline std::size_t e1_get_i(const Statistics& stats) {
    return stats.infected;
}

inline std::size_t e1_get_r(const Statistics& stats) {
    return stats.recovered;
}

inline std::size_t e1_get_v(const Statistics& stats) {
    return stats.vaccinated;
}

inline std::size_t e1_get_d(const Statistics& stats) {
    return stats.dead;
}

// Run Part E1 using the assignment's default epidemiological parameters.
inline int run_e1_experiment() {
    constexpr std::size_t GRID_SIZE = 1000;
    constexpr std::size_t INITIAL_INFECTED = 10;
    constexpr std::size_t INFECTIOUS_DAYS = 7;
    constexpr std::size_t NUMBER_OF_RUNS = 10;

    constexpr double BETA = 0.08;
    constexpr double MORTALITY = 0.01;
    constexpr double VACCINATION = 0.0;
    constexpr double MASK_FACTOR = 1.0;

    constexpr double LOCKDOWN_FACTOR = 0.3;
    constexpr double LOCKDOWN_ON = 0.02;
    constexpr double LOCKDOWN_OFF = 0.005;

    constexpr std::uint64_t FIRST_SEED = 42;

    const std::string output_directory = "results/csv";

    const std::string daily_filename =
        output_directory + "/part_e1_daily.csv";

    const std::string summary_filename =
        output_directory + "/part_e1_summary.csv";

    std::filesystem::create_directories(output_directory);

    std::cout << "\nPart E1: Default Epidemiology Experiment\n";
    std::cout << "-----------------------------------------\n";
    std::cout << "Grid size: " << GRID_SIZE
              << " x " << GRID_SIZE << '\n';
    std::cout << "Beta: " << BETA << '\n';
    std::cout << "Infectious days: " << INFECTIOUS_DAYS << '\n';
    std::cout << "Mortality: " << MORTALITY << '\n';
    std::cout << "Initial infected: " << INITIAL_INFECTED << '\n';
    std::cout << "Vaccination: " << VACCINATION << '\n';
    std::cout << "Mask factor: " << MASK_FACTOR << '\n';
    std::cout << "Lockdown factor: " << LOCKDOWN_FACTOR << '\n';
    std::cout << "Lockdown on: " << LOCKDOWN_ON << '\n';
    std::cout << "Lockdown off: " << LOCKDOWN_OFF << '\n';
    std::cout << "Independent runs: " << NUMBER_OF_RUNS << '\n';
    std::cout << "Seeds: " << FIRST_SEED
              << " to " << FIRST_SEED + NUMBER_OF_RUNS - 1 << "\n\n";

    std::vector<E1RunResult> runs;
    runs.reserve(NUMBER_OF_RUNS);

    // Run ten simulations with different deterministic seeds.
    for (std::size_t run_number = 0;
         run_number < NUMBER_OF_RUNS;
         ++run_number) {

        const std::uint64_t seed = FIRST_SEED + run_number;

        std::cout << "Running simulation "
                  << run_number + 1 << "/"
                  << NUMBER_OF_RUNS
                  << " (seed " << seed << ")...\n";

        Grid initial_grid(GRID_SIZE);

        Initialization::initialize(
            initial_grid,
            VACCINATION,
            INITIAL_INFECTED,
            seed
        );

        Simulation simulation(
            std::move(initial_grid),
            seed,
            INFECTIOUS_DAYS,
            MORTALITY,
            BETA,
            MASK_FACTOR,
            LOCKDOWN_FACTOR,
            LOCKDOWN_ON,
            LOCKDOWN_OFF
        );

        E1RunResult result;
        result.seed = seed;

        // Record day zero before the first update.
        result.daily_records.push_back({
            simulation.get_statistics(),
            simulation.effective_beta()
        });

        std::uint64_t day = 0;

        // Continue until no infected people remain.
        while (true) {
            ++day;

            const double beta_eff = simulation.effective_beta();

            const Statistics statistics =
                simulation.simulate_day(day, beta_eff);

            result.daily_records.push_back({
                statistics,
                beta_eff
            });

            // Update lockdown for the following day.
            simulation.update_lockdown(statistics);

            if (statistics.infected == 0) {
                break;
            }
        }

        const Statistics final_stats =
            result.daily_records.back().statistics;

        std::cout << "  Finished after " << day << " days"
                  << " | S: " << final_stats.susceptible
                  << " | R: " << final_stats.recovered
                  << " | V: " << final_stats.vaccinated
                  << " | D: " << final_stats.dead
                  << '\n';

        runs.push_back(std::move(result));
    }

    // Find the longest simulation.
    std::size_t maximum_days = 0;

    for (const E1RunResult& run : runs) {
        maximum_days = std::max(
            maximum_days,
            run.daily_records.size() - 1
        );
    }

    // Write the individual daily results.
    std::ofstream daily_file(daily_filename);

    if (!daily_file.is_open()) {
        throw std::runtime_error(
            "Could not open E1 daily CSV file"
        );
    }

    daily_file << "seed,day,S,I,R,V,D,beta_eff\n";
    daily_file << std::setprecision(10);

    for (const E1RunResult& run : runs) {
        for (std::size_t day = 0;
             day < run.daily_records.size();
             ++day) {

            const Statistics& stats =
                run.daily_records[day].statistics;

            daily_file
                << run.seed << ','
                << day << ','
                << stats.susceptible << ','
                << stats.infected << ','
                << stats.recovered << ','
                << stats.vaccinated << ','
                << stats.dead << ','
                << run.daily_records[day].beta_eff
                << '\n';
        }
    }

    if (!daily_file) {
        throw std::runtime_error(
            "Failed while writing E1 daily CSV"
        );
    }

    daily_file.close();

    // Write daily averages and standard deviations.
    std::ofstream summary_file(summary_filename);

    if (!summary_file.is_open()) {
        throw std::runtime_error(
            "Could not open E1 summary CSV file"
        );
    }

    summary_file
        << "day,"
        << "mean_S,sd_S,"
        << "mean_I,sd_I,"
        << "mean_R,sd_R,"
        << "mean_V,sd_V,"
        << "mean_D,sd_D\n";

    summary_file << std::setprecision(10);

    for (std::size_t day = 0;
         day <= maximum_days;
         ++day) {

        const double mean_s =
            e1_mean(runs, day, e1_get_s);

        const double mean_i =
            e1_mean(runs, day, e1_get_i);

        const double mean_r =
            e1_mean(runs, day, e1_get_r);

        const double mean_v =
            e1_mean(runs, day, e1_get_v);

        const double mean_d =
            e1_mean(runs, day, e1_get_d);

        const double sd_s =
            e1_standard_deviation(runs, day, e1_get_s, mean_s);

        const double sd_i =
            e1_standard_deviation(runs, day, e1_get_i, mean_i);

        const double sd_r =
            e1_standard_deviation(runs, day, e1_get_r, mean_r);

        const double sd_v =
            e1_standard_deviation(runs, day, e1_get_v, mean_v);

        const double sd_d =
            e1_standard_deviation(runs, day, e1_get_d, mean_d);

        summary_file
            << day << ','
            << mean_s << ',' << sd_s << ','
            << mean_i << ',' << sd_i << ','
            << mean_r << ',' << sd_r << ','
            << mean_v << ',' << sd_v << ','
            << mean_d << ',' << sd_d
            << '\n';
    }

    if (!summary_file) {
        throw std::runtime_error(
            "Failed while writing E1 summary CSV"
        );
    }

    summary_file.close();

    std::cout << "\nE1 experiment completed successfully.\n";
    std::cout << "Independent runs: " << runs.size() << '\n';
    std::cout << "Longest epidemic: " << maximum_days << " days\n";
    std::cout << "Daily results: " << daily_filename << '\n';
    std::cout << "Daily averages and spread: "
              << summary_filename << '\n';

    return 0;
}

#endif
