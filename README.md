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


## 7. Part B — Threaded Simulation

**Status: Completed**

Part B extends the sequential pandemic simulation with parallel execution using C++ threads and a persistent thread pool.

### Implemented Features

- Thread-per-day parallel simulation.
- Persistent thread-pool implementation.
- Configurable number of worker threads.
- Row-strip partitioning.
- Square-block partitioning.
- Interleaved-row partitioning.
- Configurable number of simulation chunks.
- Multiple tasks distributed among persistent worker threads.
- Double-buffered grid updates for safe parallel execution.
- Independent local population statistics collected by each thread or task.
- Thread joining and future-based task completion.
- Deterministic random number generation across all parallel execution modes.
- CSV output and grid checksum comparison for parallel verification.

### Double-Buffering Approach

The simulation uses two grids:

- **Current grid:** Read-only during a simulation day.
- **Next grid:** Each thread or task writes only to its assigned cells.

Every worker reads the current grid to determine the next state of its assigned cells. It does not modify neighbouring cells in the current grid.

After all workers complete their assigned work, their local statistics are combined and the current and next grids are swapped.

This prevents data races caused by simultaneous updates to neighbouring cells.

### Thread-Per-Day Execution

Threads are created for each simulation day.

The grid is divided into chunks, and each thread processes its assigned portion.

Three partitioning strategies are supported:

- **Row strips:** The grid is divided into horizontal strips.
- **Square blocks:** The grid is divided into smaller rectangular blocks.
- **Interleaved rows:** Each thread processes rows separated by the number of threads.

All threads are joined before the grids are swapped and the next simulation day begins.

### Persistent Thread Pool

A persistent thread pool is implemented to avoid repeatedly creating and destroying worker threads.

The pool creates a fixed number of worker threads once and reuses them throughout the simulation.

Tasks are submitted to the pool for each simulation day. Available workers retrieve and execute these tasks.

The main thread waits for all task futures to complete, combines their local statistics and swaps the grids.

The number of tasks can be greater than the number of worker threads.

The thread pool supports all three partitioning strategies: row strips, square blocks and interleaved rows.

### Thread-Pool Synchronization

The thread pool uses a mutex and condition variable to coordinate access to its shared task queue.

- The mutex protects the task queue and stopping flag.
- The condition variable allows idle workers to wait for available tasks.
- Tasks are removed from the queue while holding the mutex and executed after releasing it.
- Futures allow the main thread to wait for task completion and retrieve results.

These synchronization mechanisms are used only for thread-pool queue management. The simulation grid does not require locks or atomic operations because each worker writes only to its assigned cells in the next grid.

### Deterministic Parallel Execution

The deterministic random number generation method from Part A is reused in all parallel execution modes.

Random values depend on:

- Random seed
- Simulation day
- Cell index
- Random stream

This ensures that simulation results do not depend on which worker executes a task or the order in which tasks are completed.

### Part B Verification

The following correctness checks have been performed:

1. **Thread-per-day correctness:** Row-strip, square-block and interleaved-row modes produce identical CSV results to the sequential simulation.
2. **Thread-pool correctness:** All three partitioning strategies produce identical CSV results to the sequential simulation.
3. **Worker-count independence:** Results remain identical with 1, 2, 3, 4, 7, 8 and 16 workers.
4. **CSV comparison:** Complete CSV files, including grid checksums, are compared against the sequential reference.
5. **Automated testing:** All 42 Part B correctness tests passed.
6. **Compilation:** The project compiles using C++17 with `-Wall -Wextra -Wpedantic`.



---

## 8. Part C1 — Asynchronous Snapshot Writing

**Status: Completed**

Part C1 extends the pandemic simulation with periodic grid snapshots saved as PPM images. Both blocking and asynchronous snapshot-writing approaches are implemented.

### Implemented Features

- Periodic grid snapshots at configurable day intervals.
- PPM image output using the ASCII P3 format.
- Different RGB colours for all five population states.
- Blocking snapshot writing directly in the simulation loop.
- Asynchronous snapshot writing using `std::async`.
- Independent grid copies for background snapshot tasks.
- Configurable maximum number of pending asynchronous writes.
- Waiting for the oldest pending write when the pending-write limit is reached.
- Waiting for all remaining writes before program termination.
- Error reporting for failed snapshot writes.
- Configurable artificial I/O latency to simulate slow storage.
- Configurable snapshot output directory.

### PPM Image Format

Snapshots are saved in the Portable Pixmap (PPM) P3 format.

Each image contains:

- P3 format identifier.
- Grid width and height.
- Maximum colour value of 255.
- RGB values for every cell in the grid.

The population states use the following colours:

| Population State | RGB Colour |
|---|---|
| Susceptible | (220, 220, 220) |
| Infected | (230, 30, 30) |
| Recovered | (30, 180, 70) |
| Vaccinated | (40, 100, 230) |
| Dead | (0, 0, 0) |

### Blocking Snapshot Writing

In blocking mode, the main simulation loop writes the PPM image directly after every configured number of simulation days.

The simulation waits for the image-writing operation to finish before continuing to the next day.

This approach is simple but can increase simulation time when storage operations are slow.

### Asynchronous Snapshot Writing

In asynchronous mode, the program creates an independent copy of the current grid and submits the image-writing operation using `std::async` with `std::launch::async`.

The simulation can continue processing subsequent days while the background task writes the copied grid to a PPM file.

The independent copy is necessary because the simulation continues modifying its own grid. Without the copy, the background writer could read cells while simulation workers modify them, causing a data race.

### Pending Write Management

A deque of futures is used to track asynchronous snapshot-writing tasks.

The maximum number of pending writes is configurable using `--max-pending-writes`.

When the pending-write limit is reached, the program waits for the oldest submitted task to finish before submitting another task.

At the end of the simulation, all remaining futures are waited on. Exceptions from failed writes are caught and reported.

### Artificial I/O Latency

The `--io-latency` option adds a configurable delay in milliseconds to each snapshot-writing operation.

This allows testing the effect of slow storage on blocking and asynchronous execution.

### Snapshot Command-Line Options

| Option | Description |
|---|---|
| `--snapshot-every K` | Save a snapshot every K simulation days. Zero disables snapshots. |
| `--snapshot-mode blocking` | Use blocking snapshot writing. |
| `--snapshot-mode async` | Use asynchronous snapshot writing. |
| `--snapshot-dir DIR` | Set the snapshot output directory. |
| `--max-pending-writes Q` | Set the maximum number of pending asynchronous writes. |
| `--io-latency MS` | Set artificial I/O delay in milliseconds. |

### Part C1 Verification

The following correctness checks have been performed:

1. **PPM output:** Generated images contain valid P3 headers, dimensions and RGB pixel values.
2. **Blocking mode:** A 10-day simulation with snapshots every 5 days generated two PPM images.
3. **Asynchronous mode:** A 20-day simulation with snapshots every 2 days generated ten PPM images.
4. **Pending-write limit:** Asynchronous writing was tested with a maximum of two pending writes.
5. **Artificial latency:** Asynchronous writing was tested with a 1000 ms delay per image.
6. **Completion:** All pending asynchronous tasks completed successfully, with no reported write failures.
7. **Deterministic results:** Blocking and asynchronous simulations with identical parameters produced identical CSV files, including grid checksums.
8. **Compilation:** The project compiles using C++17 with `-Wall -Wextra -Wpedantic`.

## 9. Part C2 — Asynchronous Parameter Sweep

**Status: Completed**

Part C2 extends the simulation by running multiple independent simulations asynchronously. Each simulation uses a different combination of transmission probability, vaccination fraction and random seed.

### Implemented Features

- Configurable lists of transmission probabilities (`beta`).
- Configurable lists of vaccination fractions.
- Configurable random seeds.
- Automatic generation of all parameter combinations.
- Independent simulation state for every run.
- Asynchronous execution using `std::async`.
- Configurable maximum number of concurrent simulations.
- Collection of results as simulations finish.
- Progress reporting after each completed or failed run.
- CSV output containing one summary row per completed simulation.
- Configurable time limit for the parameter sweep.
- Stopping the launch of new simulations when the time limit expires.
- Waiting for already-running simulations to finish.
- Reporting of completed, failed and missing runs.

### Sweep Parameters

The following command-line options configure the parameter sweep:

| Option | Description |
|---|---|
| `--sweep` | Enable parameter sweep mode. |
| `--sweep-betas LIST` | Comma-separated transmission probability values. |
| `--sweep-vaccinations LIST` | Comma-separated vaccination fractions. |
| `--sweep-seeds LIST` | Comma-separated random seeds. |
| `--max-concurrent-runs N` | Maximum number of simulations running concurrently. |
| `--time-limit SECONDS` | Maximum time allowed for launching simulations. Zero means no time limit. |
| `--sweep-output FILE` | CSV file used to store simulation summaries. |

The default sweep uses:

- Beta values: `0.04, 0.08, 0.12`
- Vaccination fractions: `0.0, 0.2, 0.4`
- Random seeds: `42, 43, 44`
- Maximum concurrent simulations: `2`

This produces 27 independent simulations.

### Simulation Summary Metrics

Each completed simulation produces the following metrics:

| Metric | Description |
|---|---|
| `run_id` | Unique identifier assigned to the parameter combination. |
| `beta` | Transmission probability used in the simulation. |
| `vaccination` | Initial vaccination fraction. |
| `seed` | Random seed used for reproducibility. |
| `peak_infected_fraction` | Highest daily infected population divided by the total population. |
| `peak_day` | Simulation day on which the peak infected fraction occurs. |
| `total_infected` | Final infected + recovered + dead population, representing everyone infected during the run. |
| `total_deaths` | Final dead population. |
| `days_simulated` | Number of simulation days actually completed. |

### Asynchronous Execution

Every parameter combination is submitted as an independent asynchronous task.

Each task creates its own grid and simulation object. This keeps the simulations independent and prevents them from modifying shared simulation state.

The program limits the number of simultaneously running tasks using `--max-concurrent-runs`.

When a task finishes, its future is collected, its summary is written to the results CSV, and progress is displayed.

### Completion Order

Results are written as simulations finish rather than being sorted by their original submission order.

Consequently, the CSV `run_id` values may not appear in numerical order. This demonstrates that the program collects completed asynchronous tasks without requiring earlier-submitted tasks to finish first.

### Time-Limit Behaviour

The `--time-limit` option limits how long the program continues launching new simulations.

When the time limit expires:

1. No additional simulations are started.
2. Simulations that are already running are allowed to finish.
3. Completed results are written to the CSV.
4. Runs that were never started are reported as missing.

The program does not forcibly terminate simulations that are already running.

### Example Command

Run the default 27-combination parameter sweep:

```bash
./build/pandemic --sweep \
    --size 100 \
    --days 30 \
    --initial-infected 10 \
    --infectious-days 5 \
    --max-concurrent-runs 2 \
    --sweep-output results/csv/part_c2_sweep.csv
```

### Part C2 Verification

The following correctness checks have been performed:

1. **Basic asynchronous execution:** Two independent simulations completed successfully and produced two CSV result rows.
2. **CSV structure:** The output contains the expected nine columns and one result row per completed simulation.
3. **Concurrency limit:** The parameter sweep was tested with a maximum of two concurrent simulations.
4. **Time-limit handling:** A 27-run sweep with a one-second time limit completed four simulations, failed zero simulations and correctly reported 23 runs as missing.
5. **Active-task completion:** Simulations already running when the time limit expired were allowed to finish.
6. **Completion-order collection:** Results were recorded as asynchronous tasks completed, rather than being forced into submission order.
7. **Full parameter sweep:** All 27 combinations completed successfully, with zero failures and zero missing runs.
8. **Final CSV verification:** The full sweep CSV contained 28 lines: one header and 27 result rows.
9. **Compilation:** The project compiles using C++17 with `-Wall -Wextra -Wpedantic`.

## 10. Part D1 — Strong Scaling

### Objective

Measure the strong-scaling performance of the pandemic simulation using a fixed workload while increasing the number of worker threads.

### Experimental Configuration

The experiment follows the assignment specification:

| Parameter | Value |
|---|---:|
| Grid size | 4000 × 4000 |
| Simulation days | 200 |
| Worker counts | 1, 2, 4, 8, 16 |
| Random seed | 42 |
| Infection probability (beta) | 0.08 |
| Infectious duration | 7 days |
| Mortality probability (mu) | 0.01 |
| Initially infected | 10 |
| Vaccination fraction | 0 |
| Mask factor | 1 |
| Lockdown factor | 0.3 |
| Lockdown activation threshold | 0.02 |
| Lockdown deactivation threshold | 0.005 |
| Snapshot writing | Disabled |
| Partition strategy | Row strips |
| Task execution | Persistent thread pool |

The benchmark uses a fixed number of 200 simulation days. Grid initialization and thread-pool construction occur before timing. The measured interval covers the simulation loop, including the daily lockdown update.

Each worker-count configuration was executed five times. The median execution time is used for the scaling calculations.

### Results

| Worker threads | Median time (s) | Minimum (s) | Maximum (s) | Speedup | Efficiency | Karp–Flatt |
|---:|---:|---:|---:|---:|---:|---:|
| 1 | 73.479 | 73.176 | 75.901 | 1.000 | 100.00% | — |
| 2 | 42.959 | 42.057 | 43.530 | 1.710 | 85.52% | 0.1693 |
| 4 | 26.868 | 26.494 | 28.983 | 2.735 | 68.37% | 0.1542 |
| 8 | 19.046 | 18.892 | 19.578 | 3.858 | 48.23% | 0.1534 |
| 16 | 18.876 | 17.245 | 19.603 | 3.893 | 24.33% | 0.2074 |

### Graphs

The Python plotting script `scripts/plot_d1.py` generates the following graphs:

1. `part_d1_execution_time.png` — median execution time with minimum-to-maximum spread.
2. `part_d1_speedup.png` — measured speedup compared with ideal linear speedup.
3. `part_d1_efficiency.png` — parallel efficiency as worker count increases.
4. `part_d1_karp_flatt.png` — Karp–Flatt estimated serial fraction.
5. `part_d1_amdahl.png` — measured speedup compared with Amdahl's Law and ideal speedup.

All graphs are saved in `results/graphs/`.

### Analysis

The simulation becomes faster as the number of worker threads increases. Speedup rises from 1.000 with one worker to 2.735 with four workers and 3.858 with eight workers.

However, parallel efficiency decreases as the worker count increases. This is expected because adding workers does not produce a proportional increase in useful computation. Thread scheduling, task coordination, memory access and other parallel overheads limit the achievable speedup.

The Karp–Flatt metric estimates the effective serial fraction and parallel overhead from the measured speedup. Its values are approximately 0.15 for two to eight workers, increasing to 0.2074 at sixteen workers. This indicates that the effective non-parallel portion and overhead become more significant at the highest tested worker count.

Amdahl's Law provides a theoretical comparison between the measured speedup and the estimated serial fraction. The measured results demonstrate that speedup is limited by the serial portion of the workload and parallel overhead.

### Behaviour Beyond the Physical Core Count

The test machine has six physical CPU cores and twelve logical CPUs. With eight workers, the simulation achieves a median execution time of 19.046 seconds. Increasing the worker count to sixteen reduces the median only slightly, to 18.876 seconds.

Although sixteen workers are faster in this experiment, the improvement is very small compared with the increase in worker count. Efficiency falls from 48.23% at eight workers to 24.33% at sixteen workers.

This demonstrates diminishing returns when the number of worker threads exceeds the available physical and logical processing resources. Additional workers compete for CPU and memory resources, so they do not provide a proportional performance improvement.

### Reproducibility

The benchmark can be repeated using:

```bash
./scripts/run_d1.sh
```

Raw measurements are stored in `results/csv/part_d1_strong_scaling.csv`. The calculated median, spread, speedup, efficiency and Karp–Flatt values are stored in `results/csv/part_d1_summary.csv`.

The graphs and summary can be regenerated using:

```bash
python3 scripts/plot_d1.py
```

## 11. Part D2 — Weak Scaling

### Objective

Measure weak-scaling performance by keeping the amount of work per worker approximately constant while increasing the number of worker threads and the total grid size.

The experiment uses approximately one million cells per worker. The grid dimensions are increased as the worker count increases.

### Experimental Configuration

| Parameter | Value |
|---|---:|
| Worker counts | 1, 2, 4, 8, 16 |
| Approximate cells per worker | 1,000,000 |
| Simulation days | 200 |
| Random seed | 42 |
| Infection probability (beta) | 0.08 |
| Infectious duration | 7 days |
| Mortality probability (mu) | 0.01 |
| Initially infected | 10 |
| Vaccination fraction | 0 |
| Mask factor | 1 |
| Lockdown factor | 0.3 |
| Lockdown activation threshold | 0.02 |
| Lockdown deactivation threshold | 0.005 |
| Snapshot writing | Disabled |
| Partition strategy | Row strips |
| Task execution | Persistent thread pool |
| Repetitions per configuration | 5 |

The grid dimensions are selected to keep the work per worker approximately constant:

| Worker threads | Grid size | Total cells | Cells per worker |
|---:|---:|---:|---:|
| 1 | 1000 × 1000 | 1,000,000 | 1,000,000 |
| 2 | 1414 × 1414 | 1,999,396 | 999,698 |
| 4 | 2000 × 2000 | 4,000,000 | 1,000,000 |
| 8 | 2828 × 2828 | 7,997,584 | 999,698 |
| 16 | 4000 × 4000 | 16,000,000 | 1,000,000 |

Grid initialization and thread-pool construction occur before timing. The measured interval covers the 200-day simulation loop, including the daily lockdown update.

Each configuration was executed five times. The median execution time is used for calculating weak-scaling efficiency, while the minimum and maximum measurements show the observed spread.

### Results

| Worker threads | Median time (s) | Minimum (s) | Maximum (s) | Efficiency |
|---:|---:|---:|---:|---:|
| 1 | 4.251 | 4.181 | 4.655 | 100.00% |
| 2 | 5.054 | 4.939 | 5.767 | 84.11% |
| 4 | 6.654 | 6.272 | 7.187 | 63.89% |
| 8 | 12.208 | 11.954 | 12.403 | 34.82% |
| 16 | 22.921 | 21.110 | 23.307 | 18.55% |

Weak-scaling efficiency is calculated using:

\[
E(T)=\frac{t_1}{t_T}\times100\%
\]

where \(t_1\) is the median execution time with one worker and \(t_T\) is the median execution time with \(T\) workers.

For example, with four workers:

\[
E(4)=\frac{4.251110}{6.653814}\times100
=63.89\%
\]

Ideal weak scaling would maintain approximately the same execution time as the worker count and total problem size increase, giving an efficiency close to 100%.

### Graph

The Python plotting script `scripts/plot_d2.py` generates:

1. `part_d2_weak_scaling_efficiency.png` — measured weak-scaling efficiency with minimum-to-maximum timing variation.

The graph is saved in `results/graphs/`.

### Analysis

The results show that weak-scaling efficiency decreases as the worker count and total grid size increase. Efficiency falls from 100% with one worker to 84.11% with two workers, 63.89% with four workers, 34.82% with eight workers and 18.55% with sixteen workers.

The execution time also increases, from 4.251 seconds with one worker to 22.921 seconds with sixteen workers. Therefore, the simulation does not achieve ideal weak scaling, even though the amount of work per worker remains approximately constant.

Several hardware factors can explain this behaviour:

1. **Memory bandwidth:** Each simulation day reads the current grid and writes the next grid. As the total grid grows, memory traffic increases. The memory subsystem may not provide enough bandwidth to keep all workers supplied with data.
2. **Cache capacity:** The CPU has 16 MiB of shared L3 cache. The larger grids exceed the available cache capacity, so more memory accesses must be served by main memory.
3. **CPU resources:** The test machine has six physical cores and twelve logical CPUs. At sixteen workers, there are more worker threads than logical CPUs, leading to competition for CPU resources.
4. **Synchronization and scheduling:** Workers must finish their assigned grid regions before the grids can be swapped. Task scheduling and coordination also contribute to execution time.

### Relation to Gustafson's Law

Gustafson's law describes how parallel speedup can improve when the problem size is increased with the number of processors, assuming the parallel workload scales effectively.

In this experiment, the total grid size increases with the worker count while the work per worker remains approximately constant. This follows the scaled-problem approach underlying Gustafson's law.

However, the measured efficiency decreases substantially rather than remaining near the ideal. This indicates that hardware limitations, particularly memory bandwidth, cache capacity and the available CPU resources, prevent the simulation from scaling ideally.

The results demonstrate that increasing the number of workers and total problem size does not automatically provide proportional performance benefits.

### Reproducibility

The five-repeat benchmark can be executed using:

```bash
./scripts/run_d2.sh
```

Raw measurements are stored in `results/csv/part_d2_weak_scaling.csv`. The calculated median, minimum, maximum and efficiency values are stored in `results/csv/part_d2_summary.csv`.

The graph and summary can be regenerated using:

```bash
python3 scripts/plot_d2.py
```