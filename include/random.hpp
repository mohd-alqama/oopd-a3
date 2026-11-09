
#ifndef RANDOM_HPP
#define RANDOM_HPP

#include <cstdint>

class Random {
public:
    // Generate a deterministic 64-bit hash.
    static std::uint64_t hash(
        std::uint64_t seed,
        std::uint64_t day,
        std::uint64_t cell,
        std::uint64_t stream
    ) {
        std::uint64_t x = seed;

        x ^= day + 0x9e3779b97f4a7c15ULL
             + (x << 6) + (x >> 2);

        x ^= cell + 0x9e3779b97f4a7c15ULL
             + (x << 6) + (x >> 2);

        x ^= stream + 0x9e3779b97f4a7c15ULL
             + (x << 6) + (x >> 2);

        // SplitMix64 mixing steps.
        x += 0x9e3779b97f4a7c15ULL;
        x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
        x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
        x ^= (x >> 31);

        return x;
    }

    // Convert the hash into a value in [0, 1).
    static double random01(
        std::uint64_t seed,
        std::uint64_t day,
        std::uint64_t cell,
        std::uint64_t stream
    ) {
        const std::uint64_t value =
            hash(seed, day, cell, stream);

        return static_cast<double>(value >> 11)
               * (1.0 / 9007199254740992.0);
    }
};

#endif
