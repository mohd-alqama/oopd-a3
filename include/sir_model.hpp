
#ifndef SIR_MODEL_HPP
#define SIR_MODEL_HPP

#include <algorithm>

// Population compartments in the mathematical SIRD model.
struct SIRDState {
    double susceptible = 0.0;
    double infected = 0.0;
    double recovered = 0.0;
    double dead = 0.0;
};

struct SIRDParameters {
    double population = 0.0;
    double beta = 0.0;
    double gamma = 0.0;
    double mortality = 0.0;
};

class SIRDModel {
private:
    SIRDParameters parameters_;

    SIRDState derivative(
        const SIRDState& state,
        double beta_eff
    ) const {
        SIRDState result;

        const double infection_rate =
            beta_eff * state.susceptible *
            state.infected / parameters_.population;

        const double removal_rate =
            parameters_.gamma * state.infected;

        result.susceptible = -infection_rate;
        result.infected = infection_rate - removal_rate;
        result.recovered =
            (1.0 - parameters_.mortality) * removal_rate;
        result.dead =
            parameters_.mortality * removal_rate;

        return result;
    }

    static SIRDState add_scaled(
        const SIRDState& state,
        const SIRDState& change,
        double scale
    ) {
        return {
            state.susceptible + change.susceptible * scale,
            state.infected + change.infected * scale,
            state.recovered + change.recovered * scale,
            state.dead + change.dead * scale
        };
    }

public:
    explicit SIRDModel(const SIRDParameters& parameters)
        : parameters_(parameters) {}

    SIRDState integrate(
        const SIRDState& state,
        double beta_eff,
        double time_step
    ) const {
        // Fourth-order Runge-Kutta integration.
        const SIRDState k1 = derivative(state, beta_eff);

        const SIRDState k2 =
            derivative(add_scaled(state, k1, time_step / 2.0),
                       beta_eff);

        const SIRDState k3 =
            derivative(add_scaled(state, k2, time_step / 2.0),
                       beta_eff);

        const SIRDState k4 =
            derivative(add_scaled(state, k3, time_step),
                       beta_eff);

        SIRDState result;

        result.susceptible =
            state.susceptible + time_step / 6.0 *
            (k1.susceptible + 2.0 * k2.susceptible +
             2.0 * k3.susceptible + k4.susceptible);

        result.infected =
            state.infected + time_step / 6.0 *
            (k1.infected + 2.0 * k2.infected +
             2.0 * k3.infected + k4.infected);

        result.recovered =
            state.recovered + time_step / 6.0 *
            (k1.recovered + 2.0 * k2.recovered +
             2.0 * k3.recovered + k4.recovered);

        result.dead =
            state.dead + time_step / 6.0 *
            (k1.dead + 2.0 * k2.dead +
             2.0 * k3.dead + k4.dead);

        result.susceptible = std::max(0.0, result.susceptible);
        result.infected = std::max(0.0, result.infected);
        result.recovered = std::max(0.0, result.recovered);
        result.dead = std::max(0.0, result.dead);

        return result;
    }
};

#endif
