
#ifndef SIMULATION_HPP
#define SIMULATION_HPP

#include "grid.hpp"
#include "random.hpp"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <utility>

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

    // Add the statistics from one chunk to another.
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
    // This function reads current_ and writes next_.
    // It does not swap the grids.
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

        // Swap only after the entire grid has been updated.
        std::swap(current_, next_);

        return stats;
    }
};

#endif
