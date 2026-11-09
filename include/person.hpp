#ifndef PERSON_HPP
#define PERSON_HPP

#include <cstdint>

enum class State : std::uint8_t {
    Susceptible,
    Infected,
    Recovered,
    Vaccinated,
    Dead
};

struct Person {
    State state = State::Susceptible;
    std::uint32_t infected_days = 0;
};

#endif