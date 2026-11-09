
#ifndef CHECKSUM_HPP
#define CHECKSUM_HPP

#include "grid.hpp"

#include <cstdint>

class Checksum {
public:
    static std::uint64_t calculate(const Grid& grid) {
        constexpr std::uint64_t offset_basis =
            14695981039346656037ULL;

        constexpr std::uint64_t prime =
            1099511628211ULL;

        std::uint64_t hash = offset_basis;

        auto add_byte = [&hash](std::uint8_t byte) {
            hash ^= byte;
            hash *= prime;
        };

        // Include grid size.
        std::uint64_t size = grid.size();

        for (int i = 0; i < 8; ++i) {
            add_byte(static_cast<std::uint8_t>(size & 0xFF));
            size >>= 8;
        }

        // Include every cell in row-major order.
        for (std::size_t row = 0; row < grid.size(); ++row) {
            for (std::size_t col = 0; col < grid.size(); ++col) {
                const Person& person = grid.at(row, col);

                add_byte(static_cast<std::uint8_t>(person.state));

                std::uint32_t counter = person.infected_days;

                for (int i = 0; i < 4; ++i) {
                    add_byte(
                        static_cast<std::uint8_t>(counter & 0xFF)
                    );
                    counter >>= 8;
                }
            }
        }

        return hash;
    }
};

#endif
