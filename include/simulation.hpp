
#ifndef SIMULATION_HPP
#define SIMULATION_HPP

#include "grid.hpp"
#include "random.hpp"

#include <algorithm>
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

    std::size_t count_state(const Grid& grid, State state) const {
        std::size_t count = 0;

        for (std::size_t row = 0; row < grid.size(); ++row) {
            for (std::size_t col = 0; col < grid.size(); ++col) {
                if (grid.at(row, col).state == state) {
                    ++count;
                }
            }
        }

        return count;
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

    Statistics get_statistics() const {
        Statistics stats;

        stats.susceptible = count_state(current_, State::Susceptible);
        stats.infected = count_state(current_, State::Infected);
        stats.recovered = count_state(current_, State::Recovered);
        stats.vaccinated = count_state(current_, State::Vaccinated);
        stats.dead = count_state(current_, State::Dead);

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

    Statistics simulate_day(
        std::uint64_t day,
        double beta_eff
    ) {
        if (beta_eff < 0.0 || beta_eff > 1.0) {
            throw std::invalid_argument("Invalid effective beta");
        }

        const std::size_t n = current_.size();

        double infection_probability[9];

        for (int k = 0; k <= 8; ++k) {
            infection_probability[k] =
                1.0 - std::pow(1.0 - beta_eff, k);
        }

        Statistics stats;

        for (std::size_t row = 0; row < n; ++row) {
            for (std::size_t col = 0; col < n; ++col) {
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
            }
        }

        // Swap the grids after updating every cell.
        std::swap(current_, next_);

        // Count the states in the new current grid.
        for (std::size_t row = 0; row < n; ++row) {
            for (std::size_t col = 0; col < n; ++col) {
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
};

#endif
