
#ifndef SIMULATION_HPP
#define SIMULATION_HPP

#include "grid.hpp"
#include "random.hpp"
#include "thread_pool.hpp"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <future>
#include <stdexcept>
#include <string>
#include <thread>
#include <utility>
#include <vector>

struct Statistics {
    std::size_t susceptible = 0;
    std::size_t infected = 0;
    std::size_t recovered = 0;
    std::size_t vaccinated = 0;
    std::size_t dead = 0;
};

class Simulation {
private:
    Grid current_;
    Grid next_;

    std::uint64_t seed_;
    std::size_t infectious_days_;
    double mortality_;

    double beta_;
    double mask_factor_;
    double lockdown_factor_;
    double lockdown_on_;
    double lockdown_off_;

    bool lockdown_active_ = false;

    // Add statistics from one chunk to another.
    static void add_statistics(
        Statistics& total,
        const Statistics& partial
    ) {
        total.susceptible += partial.susceptible;
        total.infected += partial.infected;
        total.recovered += partial.recovered;
        total.vaccinated += partial.vaccinated;
        total.dead += partial.dead;
    }

public:
    Simulation(
        Grid initial_grid,
        std::uint64_t seed,
        std::size_t infectious_days,
        double mortality,
        double beta,
        double mask_factor,
        double lockdown_factor,
        double lockdown_on,
        double lockdown_off
    )
        : current_(std::move(initial_grid)),
          next_(current_.size()),
          seed_(seed),
          infectious_days_(infectious_days),
          mortality_(mortality),
          beta_(beta),
          mask_factor_(mask_factor),
          lockdown_factor_(lockdown_factor),
          lockdown_on_(lockdown_on),
          lockdown_off_(lockdown_off) {

        if (infectious_days_ == 0) {
            throw std::invalid_argument(
                "Infectious duration must be greater than zero"
            );
        }

        if (mortality_ < 0.0 || mortality_ > 1.0) {
            throw std::invalid_argument("Invalid mortality");
        }

        if (beta_ < 0.0 || beta_ > 1.0) {
            throw std::invalid_argument("Invalid beta");
        }

        if (mask_factor_ <= 0.0 || mask_factor_ > 1.0) {
            throw std::invalid_argument("Invalid mask factor");
        }

        if (lockdown_factor_ < 0.0 || lockdown_factor_ > 1.0) {
            throw std::invalid_argument("Invalid lockdown factor");
        }

        if (lockdown_on_ < 0.0 || lockdown_on_ > 1.0 ||
            lockdown_off_ < 0.0 || lockdown_off_ > 1.0 ||
            lockdown_off_ >= lockdown_on_) {
            throw std::invalid_argument("Invalid lockdown thresholds");
        }
    }

    // Return the current grid without allowing modifications.
    const Grid& get_grid() const {
        return current_;
    }

    // Count the population in the current grid.
    Statistics get_statistics() const {
        Statistics stats;

        for (std::size_t row = 0; row < current_.size(); ++row) {
            for (std::size_t col = 0; col < current_.size(); ++col) {
                switch (current_.at(row, col).state) {
                    case State::Susceptible:
                        ++stats.susceptible;
                        break;

                    case State::Infected:
                        ++stats.infected;
                        break;

                    case State::Recovered:
                        ++stats.recovered;
                        break;

                    case State::Vaccinated:
                        ++stats.vaccinated;
                        break;

                    case State::Dead:
                        ++stats.dead;
                        break;
                }
            }
        }

        return stats;
    }

    // Calculate the effective transmission probability.
    double effective_beta() const {
        double result = beta_ * mask_factor_;

        if (lockdown_active_) {
            result *= lockdown_factor_;
        }

        return result;
    }

    bool lockdown_active() const {
        return lockdown_active_;
    }

    // Called after today's update.
    // Its decision changes the transmission rate for tomorrow.
    void update_lockdown(const Statistics& stats) {
        const double population =
            static_cast<double>(current_.size() * current_.size());

        const double infected_fraction =
            static_cast<double>(stats.infected) / population;

        if (!lockdown_active_ && infected_fraction > lockdown_on_) {
            lockdown_active_ = true;
        } else if (lockdown_active_ &&
                   infected_fraction < lockdown_off_) {
            lockdown_active_ = false;
        }
    }

    // Update a rectangular section of the grid.
    //
    // Row and column end positions are exclusive.
    // Reads from current_ and writes to next_.
    // Does not swap the grids.
    Statistics update_chunk(
        std::size_t row_begin,
        std::size_t row_end,
        std::size_t col_begin,
        std::size_t col_end,
        std::uint64_t day,
        double beta_eff
    ) {
        const std::size_t n = current_.size();

        if (row_begin > row_end || row_end > n ||
            col_begin > col_end || col_end > n) {
            throw std::out_of_range(
                "Invalid chunk boundaries"
            );
        }

        double infection_probability[9];

        for (int k = 0; k <= 8; ++k) {
            infection_probability[k] =
                1.0 - std::pow(1.0 - beta_eff, k);
        }

        Statistics stats;

        for (std::size_t row = row_begin; row < row_end; ++row) {
            for (std::size_t col = col_begin; col < col_end; ++col) {
                const Person& person = current_.at(row, col);
                Person& next_person = next_.at(row, col);

                switch (person.state) {
                    case State::Susceptible: {
                        const std::size_t neighbours =
                            current_.count_infected_neighbours(row, col);

                        const double random_value =
                            Random::random01(
                                seed_, day, row * n + col, 0
                            );

                        if (random_value <
                            infection_probability[neighbours]) {
                            next_person.state = State::Infected;
                            next_person.infected_days = 0;
                        } else {
                            next_person = person;
                        }

                        break;
                    }

                    case State::Infected: {
                        const std::uint32_t new_counter =
                            person.infected_days + 1;

                        if (new_counter == infectious_days_) {
                            const double random_value =
                                Random::random01(
                                    seed_, day, row * n + col, 1
                                );

                            next_person.state =
                                (random_value < mortality_)
                                    ? State::Dead
                                    : State::Recovered;

                            next_person.infected_days = 0;
                        } else {
                            next_person.state = State::Infected;
                            next_person.infected_days = new_counter;
                        }

                        break;
                    }

                    case State::Recovered:
                    case State::Vaccinated:
                    case State::Dead:
                        next_person = person;
                        break;
                }

                // Count the state written into the next grid.
                switch (next_person.state) {
                    case State::Susceptible:
                        ++stats.susceptible;
                        break;

                    case State::Infected:
                        ++stats.infected;
                        break;

                    case State::Recovered:
                        ++stats.recovered;
                        break;

                    case State::Vaccinated:
                        ++stats.vaccinated;
                        break;

                    case State::Dead:
                        ++stats.dead;
                        break;
                }
            }
        }

        return stats;
    }

    // Sequential simulation: process the entire grid as one chunk.
    Statistics simulate_day(
        std::uint64_t day,
        double beta_eff
    ) {
        if (beta_eff < 0.0 || beta_eff > 1.0) {
            throw std::invalid_argument("Invalid effective beta");
        }

        const std::size_t n = current_.size();

        Statistics stats = update_chunk(
            0, n,
            0, n,
            day,
            beta_eff
        );

        // Swap after the entire grid has been updated.
        std::swap(current_, next_);

        return stats;
    }

    // Thread-per-day simulation using horizontal row strips.
    Statistics simulate_day_threaded(
        std::uint64_t day,
        double beta_eff,
        std::size_t chunks
    ) {
        if (beta_eff < 0.0 || beta_eff > 1.0) {
            throw std::invalid_argument("Invalid effective beta");
        }

        if (chunks == 0) {
            throw std::invalid_argument(
                "Number of chunks must be greater than zero"
            );
        }

        const std::size_t n = current_.size();

        const std::size_t task_count =
            (chunks < n) ? chunks : n;

        std::vector<std::thread> workers;
        std::vector<Statistics> partial_stats(task_count);

        workers.reserve(task_count);

        // Create one thread for each row strip.
        for (std::size_t i = 0; i < task_count; ++i) {
            const std::size_t row_begin =
                i * n / task_count;

            const std::size_t row_end =
                (i + 1) * n / task_count;

            workers.emplace_back(
                [this, &partial_stats, i,
                 row_begin, row_end, day, beta_eff]() {

                    partial_stats[i] = update_chunk(
                        row_begin,
                        row_end,
                        0,
                        current_.size(),
                        day,
                        beta_eff
                    );
                }
            );
        }

        // Wait for every thread to finish.
        for (std::thread& worker : workers) {
            worker.join();
        }

        // Combine local statistics.
        Statistics total_stats;

        for (const Statistics& partial : partial_stats) {
            add_statistics(total_stats, partial);
        }

        // Swap only after all threads have finished.
        std::swap(current_, next_);

        return total_stats;
    }

    // Thread-per-day simulation using square-block partitioning.
    Statistics simulate_day_blocked(
        std::uint64_t day,
        double beta_eff,
        std::size_t chunks
    ) {
        if (beta_eff < 0.0 || beta_eff > 1.0) {
            throw std::invalid_argument("Invalid effective beta");
        }

        if (chunks == 0) {
            throw std::invalid_argument(
                "Number of chunks must be greater than zero"
            );
        }

        const std::size_t n = current_.size();

        const std::size_t divisions =
            (chunks < n) ? chunks : n;

        const std::size_t task_count =
            divisions * divisions;

        std::vector<std::thread> workers;
        std::vector<Statistics> partial_stats(task_count);

        workers.reserve(task_count);

        // Create one thread for each square block.
        for (std::size_t block_row = 0;
             block_row < divisions;
             ++block_row) {

            for (std::size_t block_col = 0;
                 block_col < divisions;
                 ++block_col) {

                const std::size_t row_begin =
                    block_row * n / divisions;

                const std::size_t row_end =
                    (block_row + 1) * n / divisions;

                const std::size_t col_begin =
                    block_col * n / divisions;

                const std::size_t col_end =
                    (block_col + 1) * n / divisions;

                const std::size_t task_index =
                    block_row * divisions + block_col;

                workers.emplace_back(
                    [this, &partial_stats, task_index,
                     row_begin, row_end, col_begin, col_end,
                     day, beta_eff]() {

                        partial_stats[task_index] = update_chunk(
                            row_begin,
                            row_end,
                            col_begin,
                            col_end,
                            day,
                            beta_eff
                        );
                    }
                );
            }
        }

        // Wait for every block thread to finish.
        for (std::thread& worker : workers) {
            worker.join();
        }

        // Combine statistics from all blocks.
        Statistics total_stats;

        for (const Statistics& partial : partial_stats) {
            add_statistics(total_stats, partial);
        }

        // Swap only after all threads have finished.
        std::swap(current_, next_);

        return total_stats;
    }

    // Thread-per-day simulation using interleaved row partitioning.
    // Thread i processes rows i, i + T, i + 2T, and so on.
    Statistics simulate_day_interleaved(
        std::uint64_t day,
        double beta_eff,
        std::size_t chunks
    ) {
        if (beta_eff < 0.0 || beta_eff > 1.0) {
            throw std::invalid_argument("Invalid effective beta");
        }

        if (chunks == 0) {
            throw std::invalid_argument(
                "Number of chunks must be greater than zero"
            );
        }

        const std::size_t n = current_.size();

        const std::size_t task_count =
            (chunks < n) ? chunks : n;

        std::vector<std::thread> workers;
        std::vector<Statistics> partial_stats(task_count);

        workers.reserve(task_count);

        // Create one thread for each interleaved row assignment.
        for (std::size_t i = 0; i < task_count; ++i) {
            workers.emplace_back(
                [this, &partial_stats, i, task_count, n,
                 day, beta_eff]() {

                    Statistics local_stats;

                    // Thread i processes every task_count-th row.
                    for (std::size_t row = i;
                         row < n;
                         row += task_count) {

                        Statistics row_stats = update_chunk(
                            row,
                            row + 1,
                            0,
                            n,
                            day,
                            beta_eff
                        );

                        add_statistics(local_stats, row_stats);
                    }

                    partial_stats[i] = local_stats;
                }
            );
        }

        // Wait for every thread to finish.
        for (std::thread& worker : workers) {
            worker.join();
        }

        // Combine local statistics.
        Statistics total_stats;

        for (const Statistics& partial : partial_stats) {
            add_statistics(total_stats, partial);
        }

        // Swap only after all threads have finished.
        std::swap(current_, next_);

        return total_stats;
    }

    // Persistent thread-pool simulation.
    //
    // strategy:
    //   "row-strips"  - horizontal row strips
    //   "blocks"      - square blocks
    //   "interleaved" - interleaved rows
    //
    // The pool workers are reused across simulation days.
    // The number of submitted tasks can be greater than the
    // number of worker threads.
    Statistics simulate_day_pool(
        std::uint64_t day,
        double beta_eff,
        std::size_t chunks,
        ThreadPool& pool,
        const std::string& strategy
    ) {
        if (beta_eff < 0.0 || beta_eff > 1.0) {
            throw std::invalid_argument("Invalid effective beta");
        }

        if (chunks == 0) {
            throw std::invalid_argument(
                "Number of chunks must be greater than zero"
            );
        }

        if (strategy != "row-strips" &&
            strategy != "blocks" &&
            strategy != "interleaved") {
            throw std::invalid_argument(
                "Unknown thread-pool partition strategy"
            );
        }

        const std::size_t n = current_.size();

        const std::size_t divisions =
            (chunks < n) ? chunks : n;

        // Row strips and interleaved rows use one task per division.
        // Square blocks use divisions * divisions tasks.
        const std::size_t task_count =
            (strategy == "blocks")
                ? divisions * divisions
                : divisions;

        std::vector<std::future<Statistics>> results;
        results.reserve(task_count);

        if (strategy == "row-strips") {

            // Submit horizontal row-strip tasks.
            for (std::size_t i = 0; i < task_count; ++i) {
                const std::size_t row_begin =
                    i * n / task_count;

                const std::size_t row_end =
                    (i + 1) * n / task_count;

                results.push_back(pool.enqueue(
                    [this, row_begin, row_end, day, beta_eff]() {
                        return update_chunk(
                            row_begin,
                            row_end,
                            0,
                            current_.size(),
                            day,
                            beta_eff
                        );
                    }
                ));
            }
        } else if (strategy == "blocks") {

            // Submit square-block tasks.
            for (std::size_t block_row = 0;
                 block_row < divisions;
                 ++block_row) {

                for (std::size_t block_col = 0;
                     block_col < divisions;
                     ++block_col) {

                    const std::size_t row_begin =
                        block_row * n / divisions;

                    const std::size_t row_end =
                        (block_row + 1) * n / divisions;

                    const std::size_t col_begin =
                        block_col * n / divisions;

                    const std::size_t col_end =
                        (block_col + 1) * n / divisions;

                    results.push_back(pool.enqueue(
                        [this, row_begin, row_end,
                         col_begin, col_end, day, beta_eff]() {
                            return update_chunk(
                                row_begin,
                                row_end,
                                col_begin,
                                col_end,
                                day,
                                beta_eff
                            );
                        }
                    ));
                }
            }
        } else {

            // Submit interleaved-row tasks.
            for (std::size_t i = 0; i < task_count; ++i) {
                results.push_back(pool.enqueue(
                    [this, i, task_count, n, day, beta_eff]() {
                        Statistics local_stats;

                        // Task i processes rows i, i + C, i + 2C...
                        for (std::size_t row = i;
                             row < n;
                             row += task_count) {

                            Statistics row_stats = update_chunk(
                                row,
                                row + 1,
                                0,
                                n,
                                day,
                                beta_eff
                            );

                            add_statistics(local_stats, row_stats);
                        }

                        return local_stats;
                    }
                ));
            }
        }

        // Get every result. future::get() waits for its task.
        // Each task writes to a separate part of next_.
        Statistics total_stats;

        for (auto& result : results) {
            add_statistics(total_stats, result.get());
        }

        // All tasks have finished. It is now safe to swap grids.
        std::swap(current_, next_);

        return total_stats;
    }

    // Part D4: Cooperative persistent thread-pool simulation.
    //
    // The calling thread processes the first row strip.
    // The pool processes the remaining row strips.
    // Therefore, the caller counts as one of the T workers.
    Statistics simulate_day_pool_cooperative(
        std::uint64_t day,
        double beta_eff,
        std::size_t chunks,
        ThreadPool& pool
    ) {
        if (beta_eff < 0.0 || beta_eff > 1.0) {
            throw std::invalid_argument("Invalid effective beta");
        }

        if (chunks == 0) {
            throw std::invalid_argument(
                "Number of chunks must be greater than zero"
            );
        }

        const std::size_t n = current_.size();

        const std::size_t task_count =
            (chunks < n) ? chunks : n;

        std::vector<std::future<Statistics>> results;
        results.reserve(task_count - 1);

        // Submit all row strips except the first one.
        for (std::size_t i = 1; i < task_count; ++i) {
            const std::size_t row_begin =
                i * n / task_count;

            const std::size_t row_end =
                (i + 1) * n / task_count;

            results.push_back(pool.enqueue(
                [this, row_begin, row_end, day, beta_eff]() {
                    return update_chunk(
                        row_begin,
                        row_end,
                        0,
                        current_.size(),
                        day,
                        beta_eff
                    );
                }
            ));
        }

        // The calling thread handles the first row strip.
        Statistics total_stats = update_chunk(
            0,
            n / task_count,
            0,
            n,
            day,
            beta_eff
        );

        // Collect results from the pool workers.
        for (auto& result : results) {
            add_statistics(total_stats, result.get());
        }

        // All workers have finished, so it is safe to swap grids.
        std::swap(current_, next_);

        return total_stats;
    }
};

#endif
