
#ifndef GRID_HPP
#define GRID_HPP

#include "person.hpp"

#include <cstddef>
#include <limits>
#include <stdexcept>
#include <vector>

class Grid {
private:
    std::size_t size_;
    std::vector<Person> cells_;

    // Calculate the number of cells safely before allocating memory.
    static std::size_t checked_area(std::size_t size) {
        if (size == 0) {
            throw std::invalid_argument(
                "Grid size must be greater than zero"
            );
        }

        if (size > std::numeric_limits<std::size_t>::max() / size) {
            throw std::invalid_argument("Grid size is too large");
        }

        return size * size;
    }

public:
    explicit Grid(std::size_t size)
        : size_(size), cells_(checked_area(size)) {
    }

    std::size_t size() const {
        return size_;
    }

    Person& at(std::size_t row, std::size_t col) {
        return cells_.at(row * size_ + col);
    }

    const Person& at(std::size_t row, std::size_t col) const {
        return cells_.at(row * size_ + col);
    }

    std::size_t count_infected_neighbours(
        std::size_t row,
        std::size_t col
    ) const {
        if (row >= size_ || col >= size_) {
            throw std::out_of_range("Grid position is out of range");
        }

        std::size_t count = 0;

        // Examine the eight surrounding positions.
        for (int dr = -1; dr <= 1; ++dr) {
            for (int dc = -1; dc <= 1; ++dc) {

                // Do not count the current cell itself.
                if (dr == 0 && dc == 0) {
                    continue;
                }

                // Calculate neighbour row without signed conversion.
                if (dr == -1 && row == 0) {
                    continue;
                }

                if (dr == 1 && row == size_ - 1) {
                    continue;
                }

                // Calculate neighbour column without signed conversion.
                if (dc == -1 && col == 0) {
                    continue;
                }

                if (dc == 1 && col == size_ - 1) {
                    continue;
                }

                const std::size_t neighbour_row =
                    dr == -1 ? row - 1 :
                    dr == 1 ? row + 1 : row;

                const std::size_t neighbour_col =
                    dc == -1 ? col - 1 :
                    dc == 1 ? col + 1 : col;

                if (at(neighbour_row, neighbour_col).state
                    == State::Infected) {
                    ++count;
                }
            }
        }

        return count;
    }
};

#endif
