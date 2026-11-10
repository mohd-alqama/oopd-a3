
#ifndef SNAPSHOT_WRITER_HPP
#define SNAPSHOT_WRITER_HPP

#include "grid.hpp"

#include <chrono>
#include <fstream>
#include <stdexcept>
#include <string>
#include <thread>

class SnapshotWriter {
public:
    static void write_ppm(
        const Grid& grid,
        const std::string& filename,
        std::size_t io_latency_ms = 0
    ) {
        // Simulate slow storage when requested.
        if (io_latency_ms > 0) {
            std::this_thread::sleep_for(
                std::chrono::milliseconds(io_latency_ms)
            );
        }

        std::ofstream file(filename);

        if (!file.is_open()) {
            throw std::runtime_error(
                "Could not open snapshot file: " + filename
            );
        }

        const std::size_t size = grid.size();

        // P3 means an ASCII colour image.
        file << "P3\n";
        file << size << ' ' << size << '\n';
        file << "255\n";

        for (std::size_t row = 0; row < size; ++row) {
            for (std::size_t col = 0; col < size; ++col) {
                const Person& person = grid.at(row, col);

                int red = 0;
                int green = 0;
                int blue = 0;

                switch (person.state) {
                    case State::Susceptible:
                        red = 220;
                        green = 220;
                        blue = 220;
                        break;

                    case State::Infected:
                        red = 230;
                        green = 30;
                        blue = 30;
                        break;

                    case State::Recovered:
                        red = 30;
                        green = 180;
                        blue = 70;
                        break;

                    case State::Vaccinated:
                        red = 40;
                        green = 100;
                        blue = 230;
                        break;

                    case State::Dead:
                        red = 0;
                        green = 0;
                        blue = 0;
                        break;
                }

                file << red << ' '
                     << green << ' '
                     << blue << '\n';
            }
        }

        if (!file) {
            throw std::runtime_error(
                "Failed to write snapshot file: " + filename
            );
        }
    }
};

#endif
