# OOPD Assignment 3
## Parallel and Asynchronous Simulation of Pandemic Spread

### Course
CSE600

### Language
C++17

### Compiler
GCC / G++

### Development Environment
VS Code with WSL Ubuntu

---

## 1. Assignment Overview

This assignment implements a grid-based pandemic simulation.

The population is represented by an N x N grid. Each cell represents one person, and infection can spread between neighbouring cells.

The assignment is divided into five parts:

- **Part A:** Sequential Simulation
- **Part B:** Threaded Simulation
- **Part C:** Asynchronous Programming
- **Part D:** Performance Study
- **Part E:** Epidemiology

---

## 2. Part A — Sequential Simulation

**Status: Completed**

Part A implements the pandemic model using a single-threaded simulation.

### Population States

Each person can have one of five states:

| State | Description |
|---|---|
| S | Susceptible |
| I | Infected |
| R | Recovered |
| V | Vaccinated |
| D | Dead |

An infected person also maintains an infection-day counter.

### Implemented Features

- N x N population grid.
- Eight-neighbour infection model (Moore neighbourhood).
- No wraparound at grid boundaries.
- Probability-based infection transmission.
- Configurable infectious duration.
- Probability-based mortality.
- Recovery after the infectious period.
- Random initial vaccination and infection.
- Mask effectiveness.
- Lockdown activation and release thresholds.
- Configurable simulation parameters.
- Deterministic random number generation using a seed.
- Daily population statistics.
- Grid checksum for reproducibility and verification.
- CSV output containing daily simulation results.
- Early termination when no infected people remain.
- Fixed-duration mode for performance experiments.

### Infection Probability

If a susceptible person has k infected neighbours, the probability of infection is:

P(k) = 1 - (1 - beta_eff)^k

where beta_eff is the effective transmission probability after applying mask and lockdown factors.

### Deterministic Randomness

Random values are generated using a deterministic hash based on:

- Random seed
- Simulation day
- Cell index
- Random stream

Separate streams are used for infection, death and initialization.

This makes simulation results reproducible when the same parameters and seed are used.

### Lockdown Behaviour

Lockdown is activated when the infected population fraction exceeds the activation threshold.

It is released when the infected fraction falls below the release threshold.

The lockdown decision made after a simulation day affects the following day.

---

## 3. CSV Output

The simulation records daily results in CSV format.

The output contains the following columns:

| Column | Description |
|---|---|
| day | Simulation day |
| S | Susceptible population |
| I | Infected population |
| R | Recovered population |
| V | Vaccinated population |
| D | Dead population |
| beta_eff | Effective transmission probability |
| checksum | Grid checksum |

Day 0 represents the initial population before simulation begins.

CSV results are stored in:

```text
results/csv/
```

---

## 4. Building the Project

Requirements:

- GCC / G++
- C++17 support
- GNU Make

Build the project:

```bash
make
```

Clean generated build files:

```bash
make clean
```

The executable is created at:

```text
build/pandemic
```

---

## 5. Running the Simulation

Run with default parameters:

```bash
./build/pandemic
```

Example with custom parameters:

```bash
./build/pandemic \
    --size 10 \
    --days 20 \
    --seed 42 \
    --beta 0.08 \
    --infectious-days 7 \
    --mortality 0.01 \
    --initial-infected 10 \
    --vaccination 0.20 \
    --mask 0.5 \
    --lockdown-factor 0.3 \
    --lockdown-on 0.02 \
    --lockdown-off 0.005 \
    --output results/csv/part_a.csv
```

### Fixed-Duration Mode

By default, the simulation stops early if no infected people remain.

For performance experiments, use:

```bash
./build/pandemic --size 10 --days 5 --fixed-days --seed 42
```

With `--fixed-days`, the simulation executes all requested days, even if the infected population becomes zero.

### Command-Line Help

Display available options:

```bash
./build/pandemic --help
```

---

## 6. Part A Verification

The following correctness checks have been performed:

1. **Determinism:** Two runs with identical parameters and seeds produce identical CSV files.
2. **Population conservation:** The total population remains constant:

   S + I + R + V + D = N x N

3. **CSV structure:** Each output row contains exactly eight columns.
4. **Fixed-duration execution:** A five-day simulation produces seven CSV lines (header plus Day 0 through Day 5).
5. **Compilation:** The project compiles using C++17 with `-Wall -Wextra -Wpedantic`.

---