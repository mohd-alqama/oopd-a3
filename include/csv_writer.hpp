
#ifndef CSV_WRITER_HPP
#define CSV_WRITER_HPP

#include "simulation.hpp"
#include "checksum.hpp"

#include <cstdint>
#include <fstream>
#include <iomanip>
#include <stdexcept>
#include <string>

class CSVWriter {
private:
    std::ofstream file_;

public:
    explicit CSVWriter(const std::string& filename) {
        file_.open(filename);

        if (!file_.is_open()) {
            throw std::runtime_error(
                "Could not open CSV file: " + filename
            );
        }

        file_ << "day,S,I,R,V,D,beta_eff,checksum\n";
        file_ << std::setprecision(10);
    }

    void write_day(
        std::uint64_t day,
        const Statistics& stats,
        double beta_eff,
        const Grid& grid
    ) {
        const std::uint64_t checksum =
            Checksum::calculate(grid);

        file_ << day << ','
              << stats.susceptible << ','
              << stats.infected << ','
              << stats.recovered << ','
              << stats.vaccinated << ','
              << stats.dead << ','
              << beta_eff << ','
              << checksum << '\n';

        if (!file_) {
            throw std::runtime_error("Failed to write CSV data");
        }
    }
};

#endif
