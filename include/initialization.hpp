
#ifndef INITIALIZATION_HPP
#define INITIALIZATION_HPP

#include "grid.hpp"
#include "random.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <numeric>
#include <stdexcept>
#include <vector>

class Initialization {
public:
    static void initialize(
        Grid& grid,
        double vaccination_fraction,
        std::size_t initially_infected,
        std::uint64_t seed
    ) {
        const std::size_t total = grid.size() * grid.size();

        if (vaccination_fraction < 0.0 ||
            vaccination_fraction > 1.0) {
            throw std::invalid_argument(
                "Vaccination fraction must be between 0 and 1"
            );
        }

        if (initially_infected > total) {
            throw std::invalid_argument(
                "Initially infected exceeds population size"
            );
        }

        // Create a list of all cell indices.
        std::vector<std::size_t> indices(total);
        std::iota(indices.begin(), indices.end(), 0);

        // Deterministically shuffle the indices.
        for (std::size_t i = total; i > 1; --i) {
            const std::uint64_t random_value =
                Random::hash(seed, 0, i - 1, 2);

            const std::size_t j =
                static_cast<std::size_t>(random_value % i);

            std::swap(indices[i - 1], indices[j]);
        }

        // Vaccinate the selected fraction.
        const std::size_t vaccinated_count =
            static_cast<std::size_t>(
                vaccination_fraction * total
            );

        for (std::size_t i = 0; i < vaccinated_count; ++i) {
            const std::size_t index = indices[i];

            const std::size_t row = index / grid.size();
            const std::size_t col = index % grid.size();

            grid.at(row, col).state = State::Vaccinated;
        }

        // Infect susceptible people after vaccination.
        std::size_t infected_count = 0;

        for (std::size_t i = vaccinated_count;
             i < total && infected_count < initially_infected;
             ++i) {

            const std::size_t index = indices[i];

            const std::size_t row = index / grid.size();
            const std::size_t col = index % grid.size();

            Person& person = grid.at(row, col);

            person.state = State::Infected;
            person.infected_days = 0;

            ++infected_count;
        }

        if (infected_count != initially_infected) {
            throw std::invalid_argument(
                "Not enough susceptible people for initial infections"
            );
        }
    }
};

#endif
