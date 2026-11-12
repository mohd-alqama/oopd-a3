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

// ============================================================
// Part E1: Default epidemiology experiment
// ============================================================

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
              << " to " << FIRST_SEED + NUMBER_OF_RUNS - 1
              << "\n\n";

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

// ============================================================
// Part E2: Vary the infection probability (beta)
// ============================================================

// Results from one E2 simulation.
struct E2RunResult {
    double beta = 0.0;
    std::uint64_t seed = 0;

    std::size_t peak_infected = 0;
    std::uint64_t peak_day = 0;

    std::size_t total_infected = 0;
    std::size_t total_deaths = 0;

    std::uint64_t days_simulated = 0;
};

// Calculate the mean of a vector of values.
inline double e2_mean(const std::vector<double>& values) {
    if (values.empty()) {
        return 0.0;
    }

    double total = 0.0;

    for (double value : values) {
        total += value;
    }

    return total / static_cast<double>(values.size());
}

// Calculate population standard deviation.
inline double e2_standard_deviation(
    const std::vector<double>& values,
    double mean
) {
    if (values.empty()) {
        return 0.0;
    }

    double squared_difference_total = 0.0;

    for (double value : values) {
        const double difference = value - mean;
        squared_difference_total += difference * difference;
    }

    return std::sqrt(
        squared_difference_total /
        static_cast<double>(values.size())
    );
}

// Run one simulation for a particular beta and seed.
inline E2RunResult run_e2_simulation(
    double beta,
    std::uint64_t seed
) {
    constexpr std::size_t GRID_SIZE = 500;
    constexpr std::size_t INITIAL_INFECTED = 10;
    constexpr std::size_t INFECTIOUS_DAYS = 7;

    constexpr double MORTALITY = 0.01;
    constexpr double VACCINATION = 0.0;
    constexpr double MASK_FACTOR = 1.0;

    constexpr double LOCKDOWN_FACTOR = 0.3;
    constexpr double LOCKDOWN_ON = 0.02;
    constexpr double LOCKDOWN_OFF = 0.005;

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
        beta,
        MASK_FACTOR,
        LOCKDOWN_FACTOR,
        LOCKDOWN_ON,
        LOCKDOWN_OFF
    );

    E2RunResult result;
    result.beta = beta;
    result.seed = seed;

    const Statistics initial_stats =
        simulation.get_statistics();

    result.peak_infected = initial_stats.infected;
    result.peak_day = 0;

    // Continue until the epidemic ends.
    while (true) {
        ++result.days_simulated;

        const double beta_eff = simulation.effective_beta();

        const Statistics statistics =
            simulation.simulate_day(
                result.days_simulated,
                beta_eff
            );

        // Record the highest number of infected people.
        if (statistics.infected > result.peak_infected) {
            result.peak_infected = statistics.infected;
            result.peak_day = result.days_simulated;
        }

        // Update lockdown for the next day.
        simulation.update_lockdown(statistics);

        if (statistics.infected == 0) {
            // Exclude people who were vaccinated initially.
            result.total_infected =
                GRID_SIZE * GRID_SIZE
                - statistics.susceptible
                - statistics.vaccinated;

            result.total_deaths = statistics.dead;

            break;
        }
    }

    return result;
}

// Run Part E2 across beta values and ten independent seeds.
inline int run_e2_experiment() {
    constexpr std::size_t GRID_SIZE = 500;
    constexpr std::size_t RUNS_PER_BETA = 10;

    constexpr std::uint64_t FIRST_SEED = 42;

    const std::vector<double> beta_values = {
        0.01, 0.02, 0.03, 0.04, 0.06, 0.08
    };

    const std::string output_directory = "results/csv";

    const std::string runs_filename =
        output_directory + "/part_e2_runs.csv";

    const std::string summary_filename =
        output_directory + "/part_e2_summary.csv";

    std::filesystem::create_directories(output_directory);

    std::cout << "\nPart E2: Infection Probability Experiment\n";
    std::cout << "------------------------------------------\n";
    std::cout << "Grid size: " << GRID_SIZE
              << " x " << GRID_SIZE << '\n';
    std::cout << "Beta values: ";

    for (std::size_t i = 0; i < beta_values.size(); ++i) {
        std::cout << beta_values[i];

        if (i + 1 < beta_values.size()) {
            std::cout << ", ";
        }
    }

    std::cout << '\n';
    std::cout << "Runs per beta: " << RUNS_PER_BETA << '\n';
    std::cout << "Total simulations: "
              << beta_values.size() * RUNS_PER_BETA << '\n';
    std::cout << "Seeds: " << FIRST_SEED << " to "
              << FIRST_SEED + RUNS_PER_BETA - 1 << "\n\n";

    std::vector<E2RunResult> all_results;
    all_results.reserve(beta_values.size() * RUNS_PER_BETA);

    std::size_t completed_runs = 0;
    const std::size_t total_runs =
        beta_values.size() * RUNS_PER_BETA;

    // Run each beta value with ten different seeds.
    for (double beta : beta_values) {
        std::cout << "\nTesting beta = " << beta << '\n';

        for (std::size_t run_number = 0;
             run_number < RUNS_PER_BETA;
             ++run_number) {

            const std::uint64_t seed =
                FIRST_SEED + run_number;

            std::cout << "  Simulation "
                      << run_number + 1 << "/"
                      << RUNS_PER_BETA
                      << " (seed " << seed << ")...\n";

            E2RunResult result =
                run_e2_simulation(beta, seed);

            std::cout << "    Days: " << result.days_simulated
                      << " | Peak infected: "
                      << result.peak_infected
                      << " on day " << result.peak_day
                      << " | Total infected: "
                      << result.total_infected
                      << " | Deaths: "
                      << result.total_deaths
                      << '\n';

            all_results.push_back(std::move(result));

            ++completed_runs;

            std::cout << "  Overall progress: "
                      << completed_runs << "/"
                      << total_runs << '\n';
        }
    }

    // Write the individual simulation results.
    std::ofstream runs_file(runs_filename);

    if (!runs_file.is_open()) {
        throw std::runtime_error(
            "Could not open E2 runs CSV file"
        );
    }

    runs_file
        << "beta,seed,peak_infected,peak_day,"
        << "total_infected,total_deaths,days_simulated\n";

    runs_file << std::setprecision(10);

    for (const E2RunResult& result : all_results) {
        runs_file
            << result.beta << ','
            << result.seed << ','
            << result.peak_infected << ','
            << result.peak_day << ','
            << result.total_infected << ','
            << result.total_deaths << ','
            << result.days_simulated
            << '\n';
    }

    if (!runs_file) {
        throw std::runtime_error(
            "Failed while writing E2 runs CSV"
        );
    }

    runs_file.close();

    // Write averages and population standard deviations
    // for each beta value.
    std::ofstream summary_file(summary_filename);

    if (!summary_file.is_open()) {
        throw std::runtime_error(
            "Could not open E2 summary CSV file"
        );
    }

    summary_file
        << "beta,"
        << "mean_peak_infected,sd_peak_infected,"
        << "mean_peak_day,sd_peak_day,"
        << "mean_total_infected,sd_total_infected,"
        << "mean_total_deaths,sd_total_deaths,"
        << "mean_days,sd_days\n";

    summary_file << std::setprecision(10);

    for (double beta : beta_values) {
        std::vector<double> peak_infected_values;
        std::vector<double> peak_day_values;
        std::vector<double> total_infected_values;
        std::vector<double> total_deaths_values;
        std::vector<double> days_values;

        for (const E2RunResult& result : all_results) {
            if (result.beta != beta) {
                continue;
            }

            peak_infected_values.push_back(
                static_cast<double>(result.peak_infected)
            );

            peak_day_values.push_back(
                static_cast<double>(result.peak_day)
            );

            total_infected_values.push_back(
                static_cast<double>(result.total_infected)
            );

            total_deaths_values.push_back(
                static_cast<double>(result.total_deaths)
            );

            days_values.push_back(
                static_cast<double>(result.days_simulated)
            );
        }

        const double mean_peak =
            e2_mean(peak_infected_values);

        const double mean_peak_day =
            e2_mean(peak_day_values);

        const double mean_total =
            e2_mean(total_infected_values);

        const double mean_deaths =
            e2_mean(total_deaths_values);

        const double mean_days =
            e2_mean(days_values);

        summary_file
            << beta << ','
            << mean_peak << ','
            << e2_standard_deviation(
                peak_infected_values, mean_peak
            ) << ','
            << mean_peak_day << ','
            << e2_standard_deviation(
                peak_day_values, mean_peak_day
            ) << ','
            << mean_total << ','
            << e2_standard_deviation(
                total_infected_values, mean_total
            ) << ','
            << mean_deaths << ','
            << e2_standard_deviation(
                total_deaths_values, mean_deaths
            ) << ','
            << mean_days << ','
            << e2_standard_deviation(
                days_values, mean_days
            )
            << '\n';
    }

    if (!summary_file) {
        throw std::runtime_error(
            "Failed while writing E2 summary CSV"
        );
    }

    summary_file.close();

    std::cout << "\nE2 experiment completed successfully.\n";
    std::cout << "Completed simulations: "
              << all_results.size() << '\n';
    std::cout << "Individual results: "
              << runs_filename << '\n';
    std::cout << "Averages and spread: "
              << summary_filename << '\n';

    return 0;
}

// ============================================================
// Part E3: Vary the vaccination level
// ============================================================

// Results from one E3 vaccination simulation.
struct E3RunResult {
    double vaccination = 0.0;
    std::uint64_t seed = 0;
    std::size_t peak_infected = 0;
    std::uint64_t peak_day = 0;
    std::size_t total_infected = 0;
    std::size_t total_deaths = 0;
    std::uint64_t days_simulated = 0;
};

inline double e3_mean(const std::vector<double>& values) {
    if (values.empty()) {
        return 0.0;
    }

    double total = 0.0;

    for (double value : values) {
        total += value;
    }

    return total / static_cast<double>(values.size());
}

inline double e3_standard_deviation(
    const std::vector<double>& values,
    double mean
) {
    if (values.empty()) {
        return 0.0;
    }

    double squared_difference_total = 0.0;

    for (double value : values) {
        const double difference = value - mean;
        squared_difference_total += difference * difference;
    }

    return std::sqrt(
        squared_difference_total /
        static_cast<double>(values.size())
    );
}

// Run one simulation for a particular vaccination fraction and seed.
inline E3RunResult run_e3_simulation(
    double vaccination,
    std::uint64_t seed
) {
    constexpr std::size_t GRID_SIZE = 500;
    constexpr std::size_t INITIAL_INFECTED = 10;
    constexpr std::size_t INFECTIOUS_DAYS = 7;

    constexpr double BETA = 0.08;
    constexpr double MORTALITY = 0.01;
    constexpr double MASK_FACTOR = 1.0;
    constexpr double LOCKDOWN_FACTOR = 0.3;
    constexpr double LOCKDOWN_ON = 0.02;
    constexpr double LOCKDOWN_OFF = 0.005;

    Grid initial_grid(GRID_SIZE);

    // Vaccination is applied before initially infected people are selected.
    Initialization::initialize(
        initial_grid,
        vaccination,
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

    E3RunResult result;
    result.vaccination = vaccination;
    result.seed = seed;

    const Statistics initial_stats = simulation.get_statistics();
    result.peak_infected = initial_stats.infected;
    result.peak_day = 0;

    // Continue until no infected people remain.
    while (true) {
        ++result.days_simulated;

        const double beta_eff = simulation.effective_beta();

        const Statistics statistics = simulation.simulate_day(
            result.days_simulated,
            beta_eff
        );

        if (statistics.infected > result.peak_infected) {
            result.peak_infected = statistics.infected;
            result.peak_day = result.days_simulated;
        }

        simulation.update_lockdown(statistics);

        if (statistics.infected == 0) {
            // Exclude people vaccinated before the epidemic began.
            result.total_infected =
                GRID_SIZE * GRID_SIZE
                - statistics.susceptible
                - statistics.vaccinated;

            result.total_deaths = statistics.dead;
            break;
        }
    }

    return result;
}

// Run Part E3 across vaccination levels and ten independent seeds.
inline int run_e3_experiment() {
    constexpr std::size_t GRID_SIZE = 500;
    constexpr std::size_t RUNS_PER_LEVEL = 10;
    constexpr std::uint64_t FIRST_SEED = 42;

    const std::vector<double> vaccination_values = {
        0.0, 0.1, 0.2, 0.3, 0.4,
        0.5, 0.6, 0.7, 0.8, 0.9
    };

    const std::string output_directory = "results/csv";

    const std::string runs_filename =
        output_directory + "/part_e3_runs.csv";

    const std::string summary_filename =
        output_directory + "/part_e3_summary.csv";

    std::filesystem::create_directories(output_directory);

    std::cout << "\nPart E3: Vaccination Experiment\n";
    std::cout << "-------------------------------\n";
    std::cout << "Grid size: " << GRID_SIZE
              << " x " << GRID_SIZE << '\n';
    std::cout << "Beta: 0.08\n";
    std::cout << "Vaccination levels: ";

    for (std::size_t i = 0; i < vaccination_values.size(); ++i) {
        std::cout << vaccination_values[i];

        if (i + 1 < vaccination_values.size()) {
            std::cout << ", ";
        }
    }

    std::cout << '\n';
    std::cout << "Runs per vaccination level: "
              << RUNS_PER_LEVEL << '\n';
    std::cout << "Total simulations: "
              << vaccination_values.size() * RUNS_PER_LEVEL << '\n';
    std::cout << "Seeds: " << FIRST_SEED << " to "
              << FIRST_SEED + RUNS_PER_LEVEL - 1 << "\n\n";

    std::vector<E3RunResult> all_results;
    all_results.reserve(
        vaccination_values.size() * RUNS_PER_LEVEL
    );

    std::size_t completed_runs = 0;
    const std::size_t total_runs =
        vaccination_values.size() * RUNS_PER_LEVEL;

    for (double vaccination : vaccination_values) {
        std::cout << "\nTesting vaccination = "
                  << vaccination << '\n';

        for (std::size_t run_number = 0;
             run_number < RUNS_PER_LEVEL;
             ++run_number) {

            const std::uint64_t seed = FIRST_SEED + run_number;

            std::cout << "  Simulation "
                      << run_number + 1 << "/"
                      << RUNS_PER_LEVEL
                      << " (seed " << seed << ")...\n";

            E3RunResult result =
                run_e3_simulation(vaccination, seed);

            std::cout << "    Days: " << result.days_simulated
                      << " | Peak infected: "
                      << result.peak_infected
                      << " on day " << result.peak_day
                      << " | Total infected: "
                      << result.total_infected
                      << " | Deaths: "
                      << result.total_deaths
                      << '\n';

            all_results.push_back(std::move(result));

            ++completed_runs;

            std::cout << "  Overall progress: "
                      << completed_runs << "/"
                      << total_runs << '\n';
        }
    }

    // Write the individual simulation results.
    std::ofstream runs_file(runs_filename);

    if (!runs_file.is_open()) {
        throw std::runtime_error(
            "Could not open E3 runs CSV file"
        );
    }

    runs_file
        << "vaccination,seed,peak_infected,peak_day,"
        << "total_infected,total_deaths,days_simulated\n";

    runs_file << std::setprecision(10);

    for (const E3RunResult& result : all_results) {
        runs_file
            << result.vaccination << ','
            << result.seed << ','
            << result.peak_infected << ','
            << result.peak_day << ','
            << result.total_infected << ','
            << result.total_deaths << ','
            << result.days_simulated
            << '\n';
    }

    if (!runs_file) {
        throw std::runtime_error(
            "Failed while writing E3 runs CSV"
        );
    }

    runs_file.close();

    // Write averages and population standard deviations
    // for each vaccination level.
    std::ofstream summary_file(summary_filename);

    if (!summary_file.is_open()) {
        throw std::runtime_error(
            "Could not open E3 summary CSV file"
        );
    }

    summary_file
        << "vaccination,"
        << "mean_peak_infected,sd_peak_infected,"
        << "mean_peak_day,sd_peak_day,"
        << "mean_total_infected,sd_total_infected,"
        << "mean_total_deaths,sd_total_deaths,"
        << "mean_days,sd_days\n";

    summary_file << std::setprecision(10);

    for (double vaccination : vaccination_values) {
        std::vector<double> peak_infected_values;
        std::vector<double> peak_day_values;
        std::vector<double> total_infected_values;
        std::vector<double> total_deaths_values;
        std::vector<double> days_values;

        for (const E3RunResult& result : all_results) {
            if (result.vaccination != vaccination) {
                continue;
            }

            peak_infected_values.push_back(
                static_cast<double>(result.peak_infected)
            );

            peak_day_values.push_back(
                static_cast<double>(result.peak_day)
            );

            total_infected_values.push_back(
                static_cast<double>(result.total_infected)
            );

            total_deaths_values.push_back(
                static_cast<double>(result.total_deaths)
            );

            days_values.push_back(
                static_cast<double>(result.days_simulated)
            );
        }

        const double mean_peak =
            e3_mean(peak_infected_values);

        const double mean_peak_day =
            e3_mean(peak_day_values);

        const double mean_total =
            e3_mean(total_infected_values);

        const double mean_deaths =
            e3_mean(total_deaths_values);

        const double mean_days =
            e3_mean(days_values);

        summary_file
            << vaccination << ','
            << mean_peak << ','
            << e3_standard_deviation(
                peak_infected_values, mean_peak
            ) << ','
            << mean_peak_day << ','
            << e3_standard_deviation(
                peak_day_values, mean_peak_day
            ) << ','
            << mean_total << ','
            << e3_standard_deviation(
                total_infected_values, mean_total
            ) << ','
            << mean_deaths << ','
            << e3_standard_deviation(
                total_deaths_values, mean_deaths
            ) << ','
            << mean_days << ','
            << e3_standard_deviation(
                days_values, mean_days
            )
            << '\n';
    }

    if (!summary_file) {
        throw std::runtime_error(
            "Failed while writing E3 summary CSV"
        );
    }

    summary_file.close();

    std::cout << "\nE3 experiment completed successfully.\n";
    std::cout << "Completed simulations: "
              << all_results.size() << '\n';
    std::cout << "Individual results: "
              << runs_filename << '\n';
    std::cout << "Averages and spread: "
              << summary_filename << '\n';

    return 0;
}

// ============================================================
// Part E4: Masks and lockdown experiment
// ============================================================

struct E4Setting {
    std::string name;
    double mask_factor;
    double lockdown_factor;
};

struct E4RunResult {
    std::string setting;
    double mask_factor = 1.0;
    double lockdown_factor = 1.0;
    std::uint64_t seed = 0;
    std::size_t peak_infected = 0;
    std::uint64_t peak_day = 0;
    std::size_t total_infected = 0;
    std::size_t total_deaths = 0;
    std::uint64_t days_simulated = 0;
};

// Run one simulation for a particular masks/lockdown setting and seed.
inline E4RunResult run_e4_simulation(
    const E4Setting& setting,
    std::uint64_t seed
) {
    constexpr std::size_t GRID_SIZE = 500;
    constexpr std::size_t INITIAL_INFECTED = 10;
    constexpr std::size_t INFECTIOUS_DAYS = 7;

    constexpr double BETA = 0.08;
    constexpr double MORTALITY = 0.01;
    constexpr double VACCINATION = 0.0;

    constexpr double LOCKDOWN_ON = 0.02;
    constexpr double LOCKDOWN_OFF = 0.005;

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
        setting.mask_factor,
        setting.lockdown_factor,
        LOCKDOWN_ON,
        LOCKDOWN_OFF
    );

    E4RunResult result;
    result.setting = setting.name;
    result.mask_factor = setting.mask_factor;
    result.lockdown_factor = setting.lockdown_factor;
    result.seed = seed;

    const Statistics initial_stats = simulation.get_statistics();

    result.peak_infected = initial_stats.infected;
    result.peak_day = 0;

    // Continue until no infected people remain.
    while (true) {
        ++result.days_simulated;

        const double beta_eff = simulation.effective_beta();

        const Statistics statistics = simulation.simulate_day(
            result.days_simulated,
            beta_eff
        );

        if (statistics.infected > result.peak_infected) {
            result.peak_infected = statistics.infected;
            result.peak_day = result.days_simulated;
        }

        // Update lockdown for the following day.
        simulation.update_lockdown(statistics);

        if (statistics.infected == 0) {
            // Vaccinated people are excluded from total infections.
            result.total_infected =
                GRID_SIZE * GRID_SIZE
                - statistics.susceptible
                - statistics.vaccinated;

            result.total_deaths = statistics.dead;
            break;
        }
    }

    return result;
}

// Run Part E4 with ten seeds for each masks/lockdown setting.
inline int run_e4_experiment() {
    constexpr std::size_t GRID_SIZE = 500;
    constexpr std::size_t RUNS_PER_SETTING = 10;
    constexpr std::uint64_t FIRST_SEED = 42;

    // The baseline has neither masks nor an effective lockdown.
    // The remaining settings isolate masks, lockdown, or both.
    const std::vector<E4Setting> settings = {
        {"baseline", 1.0, 1.0},

        {"mask_0.8", 0.8, 1.0},
        {"mask_0.6", 0.6, 1.0},
        {"mask_0.4", 0.4, 1.0},

        {"lockdown_0.7", 1.0, 0.7},
        {"lockdown_0.5", 1.0, 0.5},
        {"lockdown_0.3", 1.0, 0.3},

        {"mask_0.6_lockdown_0.3", 0.6, 0.3}
    };

    const std::string output_directory = "results/csv";

    const std::string runs_filename =
        output_directory + "/part_e4_runs.csv";

    const std::string summary_filename =
        output_directory + "/part_e4_summary.csv";

    std::filesystem::create_directories(output_directory);

    const std::size_t total_runs =
        settings.size() * RUNS_PER_SETTING;

    std::cout << "\nPart E4: Masks and Lockdown Experiment\n";
    std::cout << "--------------------------------------\n";
    std::cout << "Grid size: " << GRID_SIZE
              << " x " << GRID_SIZE << '\n';
    std::cout << "Beta: 0.08\n";
    std::cout << "Mask factors: 1.0, 0.8, 0.6, 0.4\n";
    std::cout << "Lockdown factors: 1.0, 0.7, 0.5, 0.3\n";
    std::cout << "Runs per setting: " << RUNS_PER_SETTING << '\n';
    std::cout << "Total simulations: " << total_runs << '\n';
    std::cout << "Seeds: " << FIRST_SEED << " to "
              << FIRST_SEED + RUNS_PER_SETTING - 1 << "\n\n";

    std::vector<E4RunResult> all_results;
    all_results.reserve(total_runs);

    std::size_t completed_runs = 0;

    for (const E4Setting& setting : settings) {
        std::cout << "\nTesting setting: " << setting.name
                  << " (mask=" << setting.mask_factor
                  << ", lockdown=" << setting.lockdown_factor
                  << ")\n";

        for (std::size_t run_number = 0;
             run_number < RUNS_PER_SETTING;
             ++run_number) {

            const std::uint64_t seed = FIRST_SEED + run_number;

            std::cout << "  Simulation "
                      << run_number + 1 << "/"
                      << RUNS_PER_SETTING
                      << " (seed " << seed << ")...\n";

            E4RunResult result =
                run_e4_simulation(setting, seed);

            std::cout << "    Days: " << result.days_simulated
                      << " | Peak infected: "
                      << result.peak_infected
                      << " on day " << result.peak_day
                      << " | Total infected: "
                      << result.total_infected
                      << " | Deaths: "
                      << result.total_deaths
                      << '\n';

            all_results.push_back(std::move(result));

            ++completed_runs;

            std::cout << "  Overall progress: "
                      << completed_runs << "/"
                      << total_runs << '\n';
        }
    }

    // Write individual simulation results.
    std::ofstream runs_file(runs_filename);

    if (!runs_file.is_open()) {
        throw std::runtime_error(
            "Could not open E4 runs CSV file"
        );
    }

    runs_file
        << "setting,mask_factor,lockdown_factor,seed,"
        << "peak_infected,peak_day,total_infected,"
        << "total_deaths,days_simulated\n";

    runs_file << std::setprecision(10);

    for (const E4RunResult& result : all_results) {
        runs_file
            << result.setting << ','
            << result.mask_factor << ','
            << result.lockdown_factor << ','
            << result.seed << ','
            << result.peak_infected << ','
            << result.peak_day << ','
            << result.total_infected << ','
            << result.total_deaths << ','
            << result.days_simulated
            << '\n';
    }

    if (!runs_file) {
        throw std::runtime_error(
            "Failed while writing E4 runs CSV"
        );
    }

    runs_file.close();

    // Write means and population standard deviations for each setting.
    std::ofstream summary_file(summary_filename);

    if (!summary_file.is_open()) {
        throw std::runtime_error(
            "Could not open E4 summary CSV file"
        );
    }

    summary_file
        << "setting,mask_factor,lockdown_factor,"
        << "mean_peak_infected,sd_peak_infected,"
        << "mean_peak_day,sd_peak_day,"
        << "mean_total_infected,sd_total_infected,"
        << "mean_total_deaths,sd_total_deaths,"
        << "mean_days,sd_days\n";

    summary_file << std::setprecision(10);

    for (const E4Setting& setting : settings) {
        std::vector<double> peak_infected_values;
        std::vector<double> peak_day_values;
        std::vector<double> total_infected_values;
        std::vector<double> total_deaths_values;
        std::vector<double> days_values;

        for (const E4RunResult& result : all_results) {
            if (result.setting != setting.name) {
                continue;
            }

            peak_infected_values.push_back(
                static_cast<double>(result.peak_infected)
            );

            peak_day_values.push_back(
                static_cast<double>(result.peak_day)
            );

            total_infected_values.push_back(
                static_cast<double>(result.total_infected)
            );

            total_deaths_values.push_back(
                static_cast<double>(result.total_deaths)
            );

            days_values.push_back(
                static_cast<double>(result.days_simulated)
            );
        }

        const double mean_peak =
            e3_mean(peak_infected_values);

        const double mean_peak_day =
            e3_mean(peak_day_values);

        const double mean_total =
            e3_mean(total_infected_values);

        const double mean_deaths =
            e3_mean(total_deaths_values);

        const double mean_days =
            e3_mean(days_values);

        summary_file
            << setting.name << ','
            << setting.mask_factor << ','
            << setting.lockdown_factor << ','
            << mean_peak << ','
            << e3_standard_deviation(
                peak_infected_values, mean_peak
            ) << ','
            << mean_peak_day << ','
            << e3_standard_deviation(
                peak_day_values, mean_peak_day
            ) << ','
            << mean_total << ','
            << e3_standard_deviation(
                total_infected_values, mean_total
            ) << ','
            << mean_deaths << ','
            << e3_standard_deviation(
                total_deaths_values, mean_deaths
            ) << ','
            << mean_days << ','
            << e3_standard_deviation(
                days_values, mean_days
            )
            << '\n';
    }

    if (!summary_file) {
        throw std::runtime_error(
            "Failed while writing E4 summary CSV"
        );
    }

    summary_file.close();

    std::cout << "\nE4 experiment completed successfully.\n";
    std::cout << "Completed simulations: "
              << all_results.size() << '\n';
    std::cout << "Individual results: "
              << runs_filename << '\n';
    std::cout << "Averages and spread: "
              << summary_filename << '\n';

    return 0;
}

// ============================================================
// Part E5: Compare the grid model with the mathematical SIRD model
// ============================================================

#include "sir_model.hpp"

// One daily row from the E1 ensemble summary.
struct E5GridDailyRecord {
    std::size_t day = 0;
    double mean_s = 0.0;
    double sd_s = 0.0;
    double mean_i = 0.0;
    double sd_i = 0.0;
    double mean_r = 0.0;
    double sd_r = 0.0;
    double mean_d = 0.0;
    double sd_d = 0.0;
};

// Read the E1 summary CSV. E1 stores the ensemble mean and population SD.
inline std::vector<E5GridDailyRecord> read_e5_grid_summary(
    const std::string& filename
) {
    std::ifstream input(filename);

    if (!input.is_open()) {
        throw std::runtime_error(
            "Could not open " + filename +
            ". Run Part E1 first so its grid results are available."
        );
    }

    std::string line;
    std::getline(input, line); // Skip the CSV header.

    std::vector<E5GridDailyRecord> records;

    while (std::getline(input, line)) {
        if (line.empty()) {
            continue;
        }

        std::vector<double> values;
        std::size_t start = 0;

        while (true) {
            const std::size_t comma = line.find(',', start);
            const std::string field = line.substr(
                start,
                comma == std::string::npos
                    ? std::string::npos
                    : comma - start
            );

            values.push_back(std::stod(field));

            if (comma == std::string::npos) {
                break;
            }

            start = comma + 1;
        }

        if (values.size() != 11) {
            throw std::runtime_error(
                "Unexpected column count in E1 summary CSV."
            );
        }

        E5GridDailyRecord record;
        record.day = static_cast<std::size_t>(values[0]);
        record.mean_s = values[1];
        record.sd_s = values[2];
        record.mean_i = values[3];
        record.sd_i = values[4];
        record.mean_r = values[5];
        record.sd_r = values[6];
        record.mean_d = values[9];
        record.sd_d = values[10];

        records.push_back(record);
    }

    if (records.empty()) {
        throw std::runtime_error(
            "E1 summary CSV contains no daily records."
        );
    }

    return records;
}

// Run the deterministic mathematical SIRD model and record one row per day.
inline std::vector<SIRDState> run_e5_sird_model(
    std::size_t maximum_days
) {
    constexpr double POPULATION = 1000000.0;
    constexpr double INITIAL_INFECTED = 10.0;
    constexpr double INITIAL_SUSCEPTIBLE =
        POPULATION - INITIAL_INFECTED;
    constexpr double MORTALITY = 0.01;

    // Approximate conversion from the grid's per-neighbour probability
    // to a homogeneous-mixing contact rate: 8 neighbours * 0.08.
    // This is a modelling approximation, not an exact equivalence.
    constexpr double SIR_BETA = 8.0 * 0.08;
    constexpr double GAMMA = 1.0 / 7.0;

    constexpr double MASK_FACTOR = 1.0;
    constexpr double LOCKDOWN_FACTOR = 0.3;
    constexpr double LOCKDOWN_ON = 0.02;
    constexpr double LOCKDOWN_OFF = 0.005;

    constexpr double TIME_STEP = 0.1;
    constexpr std::size_t STEPS_PER_DAY = 10;
    constexpr double INFECTED_CUTOFF = 1.0e-6;

    const SIRDParameters parameters{
        POPULATION,
        SIR_BETA,
        GAMMA,
        MORTALITY
    };

    const SIRDModel model(parameters);

    SIRDState state{
        INITIAL_SUSCEPTIBLE,
        INITIAL_INFECTED,
        0.0,
        0.0
    };

    std::vector<SIRDState> daily_records;
    daily_records.reserve(maximum_days + 1);
    daily_records.push_back(state); // Day zero.

    bool lockdown_active = false;

    for (std::size_t day = 1; day <= maximum_days; ++day) {
        double beta_eff = SIR_BETA * MASK_FACTOR;

        if (lockdown_active) {
            beta_eff *= LOCKDOWN_FACTOR;
        }

        // Keep beta_eff fixed during this day. A lockdown decision based
        // on today's final totals is applied from the following day.
        for (std::size_t step = 0; step < STEPS_PER_DAY; ++step) {
            state = model.integrate(state, beta_eff, TIME_STEP);
        }

        daily_records.push_back(state);

        const double infected_fraction =
            state.infected / POPULATION;

        if (!lockdown_active &&
            infected_fraction > LOCKDOWN_ON) {
            lockdown_active = true;
        } else if (lockdown_active &&
                   infected_fraction < LOCKDOWN_OFF) {
            lockdown_active = false;
        }

        if (state.infected < INFECTED_CUTOFF) {
            break;
        }
    }

    return daily_records;
}

// Run Part E5. This reuses the ten-seed E1 results rather than repeating
// the expensive 1000 x 1000 grid simulations.
inline int run_e5_experiment() {
    constexpr std::size_t POPULATION = 1000000;

    const std::string grid_summary_filename =
        "results/csv/part_e1_summary.csv";

    const std::string output_directory = "results/csv";
    const std::string comparison_filename =
        output_directory + "/part_e5_comparison.csv";

    std::filesystem::create_directories(output_directory);

    std::cout << "\nPart E5: Grid Model vs Mathematical SIRD Model\n";
    std::cout << "-----------------------------------------------\n";
    std::cout << "Population: " << POPULATION << '\n';
    std::cout << "Grid data: " << grid_summary_filename << '\n';
    std::cout << "Mathematical model: SIRD with RK4 integration\n";
    std::cout << "Approximate SIR beta: 0.64 per day\n";
    std::cout << "Removal rate gamma: 1/7 per day\n";
    std::cout << "Mortality: 0.01\n";
    std::cout << "Lockdown factor: 0.3\n";
    std::cout << "Lockdown thresholds: 0.02 / 0.005\n\n";

    const std::vector<E5GridDailyRecord> grid_records =
        read_e5_grid_summary(grid_summary_filename);

    const std::size_t grid_maximum_day =
        grid_records.back().day;

    const std::vector<SIRDState> sir_records =
        run_e5_sird_model(grid_maximum_day);

    const std::size_t sir_maximum_day =
        sir_records.size() - 1;

    const std::size_t maximum_day =
        std::max(grid_maximum_day, sir_maximum_day);

    std::ofstream output(comparison_filename);

    if (!output.is_open()) {
        throw std::runtime_error(
            "Could not open E5 comparison CSV file."
        );
    }

    output
        << "day,"
        << "grid_mean_S,grid_sd_S,sird_S,"
        << "grid_mean_I,grid_sd_I,sird_I,"
        << "grid_mean_R,grid_sd_R,sird_R,"
        << "grid_mean_D,grid_sd_D,sird_D\n";

    output << std::setprecision(10);

    for (std::size_t day = 0; day <= maximum_day; ++day) {
        // The E1 summary contains every day through grid_maximum_day.
        // If the SIRD solution runs longer, retain the final grid values.
        const std::size_t grid_index =
            std::min(day, grid_records.size() - 1);

        // Likewise, hold the final SIRD state if the grid runs longer.
        const std::size_t sir_index =
            std::min(day, sir_records.size() - 1);

        const E5GridDailyRecord& grid =
            grid_records[grid_index];

        const SIRDState& sir =
            sir_records[sir_index];

        output
            << day << ','
            << grid.mean_s << ','
            << grid.sd_s << ','
            << sir.susceptible << ','
            << grid.mean_i << ','
            << grid.sd_i << ','
            << sir.infected << ','
            << grid.mean_r << ','
            << grid.sd_r << ','
            << sir.recovered << ','
            << grid.mean_d << ','
            << grid.sd_d << ','
            << sir.dead
            << '\n';
    }

    if (!output) {
        throw std::runtime_error(
            "Failed while writing E5 comparison CSV."
        );
    }

    output.close();

    std::cout << "E5 experiment completed successfully.\n";
    std::cout << "Grid ensemble days: " << grid_maximum_day << '\n';
    std::cout << "SIRD model days: " << sir_maximum_day << '\n';
    std::cout << "Comparison rows: " << maximum_day + 1 << '\n';
    std::cout << "Comparison CSV: " << comparison_filename << '\n';
    std::cout << "\nNote: beta=0.64/day is an approximate mapping from\n";
    std::cout << "eight possible grid neighbours at probability 0.08.\n";
    std::cout << "The grid and homogeneous-mixing SIRD models are not\n";
    std::cout << "expected to produce identical epidemic curves.\n";

    return 0;
}

#endif