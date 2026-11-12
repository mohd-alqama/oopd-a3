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

## 12. Part D3 — Size of Work Units

### Objective

Part D3 investigates how the size and distribution of work units affect parallel simulation performance. It contains three experiments:

1. Varying the number of chunks.
2. Comparing three grid partitioning strategies.
3. Comparing thread-per-day execution with a persistent thread pool for different grid sizes.

All experiments were performed on the same machine using six physical CPU cores, with five repetitions for every configuration. Each simulation ran for 200 days.

### D3.1 — Effect of Chunk Count

The assignment asks us to use T equal to the number of physical CPU cores and vary the number of chunks C from T to 64T.

Our CPU has six physical cores, so:

- T = 6 workers.
- Minimum chunk count = T = 6.
- Maximum chunk count = 64T = 384.

The tested chunk counts were 6, 12, 24, 48, 96, 192 and 384.

#### Experimental configuration

| Parameter | Value |
|---|---:|
| Grid size | 1000 × 1000 |
| Physical cores / workers (T) | 6 |
| Simulation days | 200 |
| Chunk counts (C) | 6, 12, 24, 48, 96, 192, 384 |
| Repetitions per configuration | 5 |

#### Results

| Chunks (C) | Median time (s) | Spread (s) |
|---:|---:|---:|
| 6 | 1.325940 | 0.364285 |
| 12 | 1.125180 | 0.064118 |
| 24 | 1.055680 | 0.059111 |
| 48 | 1.077170 | 0.210154 |
| 96 | 1.018017 | 0.129983 |
| 192 | 1.001271 | 0.098688 |
| 384 | 1.043292 | 0.034671 |

Spread is calculated as:

Spread = Maximum execution time - Minimum execution time.

#### Best chunk count and explanation

The best tested configuration was **192 chunks**, with a median execution time of approximately 1.001 seconds.

Increasing the chunk count from 6 to 192 generally improved performance. Dividing the grid into more work units gives the six workers smaller tasks to process and more opportunities to distribute the work.

However, increasing the chunk count to 384 did not improve the median execution time. Smaller work units can require more task scheduling and coordination. When the number of tasks becomes too large, this additional overhead can reduce the benefit of finer work distribution.

Therefore, 192 chunks provided the best balance among the tested configurations. This is the best measured value for this grid size and machine, not necessarily the theoretical optimum for every workload.

Graph: `results/graphs/part_d3_chunks.png`

### D3.2 — Comparison of Grid Partitioning Strategies

The assignment asks us to compare three ways of dividing the grid:

1. Row strips.
2. Square blocks.
3. Interleaved rows.

All three strategies were tested using the same grid size, six workers and 200 simulation days.

#### How the strategies divide the grid

**1. Row strips**

The grid is divided into horizontal groups of consecutive rows. Each task processes its assigned rows.

With six divisions, six row-strip tasks are created. This is a simple partitioning method with contiguous regions of the grid.

**2. Square blocks**

The grid is divided into smaller rectangular regions arranged in a two-dimensional layout.

With six divisions in each dimension, the grid produces 6 × 6 = 36 square-block tasks. Each task processes one block.

**3. Interleaved rows**

Rows are distributed among tasks in an alternating pattern. For example, with six tasks, each task processes every sixth row assigned to it.

This distributes rows across the grid rather than assigning each task one continuous group of rows.

#### Experimental configuration

| Parameter | Value |
|---|---:|
| Grid size | 1000 × 1000 |
| Workers | 6 |
| Simulation days | 200 |
| Repetitions per strategy | 5 |

#### Results

| Strategy | Number of tasks | Median time (s) | Spread (s) |
|---|---:|---:|---:|
| Row strips | 6 | 1.318425 | 0.052899 |
| Square blocks | 36 | 1.074767 | 0.033595 |
| Interleaved rows | 6 | 1.343197 | 0.116312 |

#### Comparison and explanation

Square blocks achieved the lowest median execution time of approximately 1.075 seconds.

Row strips were approximately 22.7% slower than square blocks, while interleaved rows were approximately 25.0% slower.

Square blocks divide the grid in both dimensions, providing smaller two-dimensional work regions. This arrangement performed best in our measured experiment.

Row strips assign large continuous groups of rows to tasks. Interleaved rows distribute rows across the grid, but their access pattern may be less favourable for memory locality.

An important consideration is that these strategies do not create the same number of tasks:

- Row strips: 6 tasks.
- Square blocks: 36 tasks.
- Interleaved rows: 6 tasks.

Therefore, this experiment compares the implemented partitioning strategies with their natural task counts. It does not isolate the partitioning pattern while holding the task count constant.

For this grid size and machine, square blocks gave the best measured performance.

Graph: `results/graphs/part_d3_partitions.png`

### D3.3 — Thread-per-day Versus Persistent Thread Pool

The assignment asks us to compare thread-per-day execution with a persistent thread pool for small grid sizes from N = 50 to N = 1000. It also asks us to identify the smallest grid size at which parallel execution becomes faster than sequential execution.

We compared three execution models:

**1. Sequential execution**

The simulation processes the grid using one thread without parallel task execution.

**2. Thread-per-day execution**

For every simulation day, six worker threads are created. Each thread processes its assigned grid region. All threads are joined before the next day begins.

**3. Persistent thread pool**

Six worker threads are created once and reused for all simulation days. Tasks are submitted to the pool instead of creating new threads every day.

#### Experimental configuration

| Parameter | Value |
|---|---:|
| Worker threads for parallel models | 6 |
| Grid sizes | 50, 100, 200, 300, 500, 750, 1000 |
| Simulation days | 200 |
| Repetitions per configuration | 5 |

#### Results

The following table reports median execution times in seconds.

| Grid size | Sequential | Thread-per-day | Thread pool |
|---:|---:|---:|---:|
| 50 × 50 | 0.003265 | 0.084778 | 0.013469 |
| 100 × 100 | 0.019949 | 0.073669 | 0.021400 |
| 200 × 200 | 0.110889 | 0.090298 | 0.053475 |
| 300 × 300 | 0.279110 | 0.147174 | 0.111636 |
| 500 × 500 | 0.916434 | 0.366879 | 0.359941 |
| 750 × 750 | 2.135302 | 0.776722 | 0.871042 |
| 1000 × 1000 | 4.511021 | 1.466613 | 1.469733 |

#### Smallest grid where parallel execution is faster

The results show that:

- At 50 × 50 and 100 × 100, sequential execution is faster than both parallel models.
- At 200 × 200, both thread-per-day and thread-pool execution become faster than sequential execution.
- At all larger tested grid sizes, both parallel models remain faster than sequential execution.

Therefore, the smallest tested grid size at which a parallel version is faster than the sequential version is **200 × 200**, for both parallel models.

#### Explanation of the results

For small grids, the amount of work per simulation day is relatively small. Creating threads, distributing tasks and waiting for workers to finish introduces overhead. This overhead can be greater than the time saved by processing the grid in parallel. Consequently, sequential execution performs better for the 50 × 50 and 100 × 100 grids.

As the grid size increases, the simulation requires more computation. The work becomes large enough for parallel processing to compensate for the additional overhead.

The persistent thread pool avoids repeatedly creating and destroying worker threads. It creates its workers once and reuses them across simulation days, reducing thread-management overhead.

However, the measurements do not show that the thread pool is consistently faster than thread-per-day execution. The pool was slightly faster at 500 × 500, while thread-per-day was faster at 750 × 750 and 1000 × 1000. These differences show that performance also depends on task scheduling, workload size and measurement variation.

Overall, the experiment demonstrates that parallelism is most beneficial when the simulation workload is sufficiently large to outweigh the overhead of thread creation and task coordination.

Graph: `results/graphs/part_d3_models.png`

### Measurement Methodology

The following methodology was used for all D3 experiments:

- The machine has six physical cores and twelve logical CPUs.
- Six workers were used for the parallel experiments.
- Every configuration was repeated five times.
- The median execution time is reported.
- Spread is calculated as maximum time minus minimum time.
- Grid initialization and thread-pool creation are outside the timed interval.
- The timed interval covers the simulation loop, including daily lockdown updates.
- CSV writing and graph generation are outside the timed interval.
- All experiments were run on the same machine.

### Reproducibility

All three D3 experiments can be repeated using:

```bash
./scripts/run_d3.sh
```


## 13. Part D4 — Parallelism Within Runs vs Across Runs

### Objective

This experiment compares using parallel threads within individual simulations against running multiple independent simulations concurrently.

The benchmark uses the six physical CPU cores available on the AMD Ryzen 5 5625U. The 32 independent simulations use four beta values (0.04, 0.08, 0.12, 0.16), two vaccination levels (0.0, 0.2), and four seeds (42, 43, 44, 45).

### Configuration

- Independent simulations: 32
- Grid size: 300 × 300
- Maximum days per simulation: 100
- Early stopping: enabled
- Physical cores: 6
- Allocations tested: 1 × 6, 2 × 3, 3 × 2, and 6 × 1
- Repetitions: 5 per allocation
- Timing: starts after simulation initialization and thread-pool creation; includes execution and completion of all simulations.
- No snapshots are written during the benchmark.

Each allocation satisfies R × T = 6, where R is the number of concurrent runs and T is the number of threads assigned to each run.

### Results

| Concurrent runs (R) | Threads per run (T) | Median time (s) | Minimum (s) | Maximum (s) | Spread (s) | Median throughput (runs/s) |
|---:|---:|---:|---:|---:|---:|---:|
| 1 | 6 | 1.5340 | 1.4856 | 1.6070 | 0.1213 | 20.8607 |
| 2 | 3 | 1.4335 | 1.3717 | 1.6238 | 0.2521 | 22.3234 |
| 3 | 2 | 1.4847 | 1.3519 | 1.6408 | 0.2890 | 21.5536 |
| 6 | 1 | 1.3771 | 1.3376 | 1.5201 | 0.1825 | 23.2366 |

### Graphs

- `results/graphs/part_d4_total_time.png` — total completion time for each allocation.
- `results/graphs/part_d4_runs_per_second.png` — simulation throughput for each allocation.

### Analysis

The best allocation was **6 concurrent runs with 1 thread per run**, achieving a median throughput of 23.2366 runs per second and a median completion time of 1.3771 seconds.

This allocation performed best because the simulations are independent. Assigning one physical core to each simulation avoids much of the coordination and synchronization overhead associated with dividing a single simulation among multiple threads.

The 1 × 6 allocation had the lowest throughput at 20.8607 runs per second. Although it uses six threads within one simulation, the additional parallel coordination does not provide enough benefit for this workload to outperform running independent simulations concurrently.

The 2 × 3 and 3 × 2 allocations produced intermediate results. Their performance shows that a mixture of within-run and across-run parallelism can be effective, but was not optimal in this experiment.

The simulations can finish at different times because their infection parameters and progression differ. Running several independent simulations concurrently allows the available workers to move on to other simulations as individual runs finish.

### Memory considerations

Each simulation maintains two grids of 300 × 300 cells. Assuming each `Person` occupies 8 bytes, the two grids require approximately 1.44 MB per simulation, or approximately 46.08 MB for all 32 simulations, excluding other object and thread overhead.

All 32 simulations are initialized before timing in this benchmark. Therefore, the simulation-grid memory requirement is approximately constant across the four allocations. A design that initializes simulations only when execution slots become available could reduce peak memory usage.

### Conclusion

For this workload and hardware, running six independent simulations with one thread each provided the best throughput. This demonstrates that parallelism across independent simulations can be more effective than adding threads within each simulation when the individual simulations are relatively small.


## 14. Part D5 — Hiding Snapshot I/O Time

### Objective

The objective of this experiment is to compare the total execution time of simulations using no snapshots, blocking snapshot writes, and asynchronous snapshot writes.

The experiment investigates how I/O latency, snapshot interval K, and maximum pending asynchronous writes Q affect execution time, memory usage, and the amount of I/O time hidden by asynchronous execution.

### Experimental configuration

- Grid size: 300 × 300.
- Simulation duration: 100 fixed days.
- Repetitions: 5 per configuration.
- Snapshot intervals (K): 5 and 10 days.
- Artificial I/O latency: 0, 20, and 100 milliseconds per snapshot.
- Maximum pending asynchronous writes (Q): 1, 2, and 4.
- Modes: no snapshots, blocking snapshots, and asynchronous snapshots.
- Total configurations: 25.
- Total measurements: 125.

The same machine and simulation parameters were used for all measurements.

Grid initialization, output-directory setup, and asynchronous manager creation were excluded from the timed interval. Timing included the simulation loop, snapshot generation and writing, artificial I/O delay, asynchronous queue backpressure, and the final wait for all pending asynchronous writes.

Each configuration was repeated five times. The median was used as the representative execution time, and spread was calculated as maximum time minus minimum time.

### Results

The no-snapshot baseline had a median execution time of **0.172488 seconds**, with a spread of 0.012513 seconds.

The following table reports median execution times in seconds:

| K | I/O latency | Blocking | Async Q=1 | Async Q=2 | Async Q=4 |
|---:|---:|---:|---:|---:|---:|
| 5 | 0 ms | 0.402099 | 0.227038 | 0.204159 | 0.210004 |
| 5 | 20 ms | 0.785695 | 0.626558 | 0.326613 | 0.219373 |
| 5 | 100 ms | 2.381219 | 2.236197 | 1.133884 | 0.595375 |
| 10 | 0 ms | 0.272331 | 0.189602 | 0.188900 | 0.199695 |
| 10 | 20 ms | 0.474109 | 0.327336 | 0.205946 | 0.210763 |
| 10 | 100 ms | 1.279187 | 1.129200 | 0.591065 | 0.368392 |

### Graphs

The plotting script generates the following graphs:

- `results/graphs/part_d5_time_K5_L0.png`
- `results/graphs/part_d5_time_K5_L20.png`
- `results/graphs/part_d5_time_K5_L100.png`
- `results/graphs/part_d5_time_K10_L0.png`
- `results/graphs/part_d5_time_K10_L20.png`
- `results/graphs/part_d5_time_K10_L100.png`
- `results/graphs/part_d5_hidden_io_K5.png`
- `results/graphs/part_d5_hidden_io_K10.png`
- `results/graphs/part_d5_queue_effect.png`

The summary measurements are saved in `results/csv/part_d5_summary.csv`, while the raw measurements are saved in `results/csv/part_d5_snapshot_io.csv`.

### How much I/O time does asynchronous writing hide?

The estimated percentage of additional blocking I/O time avoided by asynchronous writing is calculated as:

\[
H =
\frac{T_{\text{blocking}}-T_{\text{async}}}
{T_{\text{blocking}}-T_{\text{baseline}}}
\times 100
\]

Where:

- \(T_{\text{blocking}}\) is the median blocking execution time.
- \(T_{\text{async}}\) is the median asynchronous execution time.
- \(T_{\text{baseline}}\) is the median execution time without snapshots.

The calculated results are:

| K | I/O latency | Q=1 | Q=2 | Q=4 |
|---:|---:|---:|---:|---:|
| 5 | 0 ms | 76.24% | 86.21% | 83.66% |
| 5 | 20 ms | 25.95% | 74.87% | 92.35% |
| 5 | 100 ms | 6.57% | 56.47% | 80.85% |
| 10 | 0 ms | 82.86% | 83.56% | 72.75% |
| 10 | 20 ms | 48.66% | 88.91% | 87.31% |
| 10 | 100 ms | 13.55% | 62.18% | 82.30% |

The best result was obtained with K=5, 20 ms latency, and Q=4. Asynchronous writing avoided approximately 92.35% of the additional blocking I/O time.

This percentage estimates the time avoided relative to blocking writes. It does not mean that the I/O itself has disappeared. The asynchronous implementation still waits for outstanding writes before the timer stops.

### Effect of K and I/O latency

Increasing K from 5 to 10 reduces the number of snapshots from 20 to 10 during the 100-day simulation. This reduces the total amount of snapshot writing and generally lowers execution time.

Increasing artificial I/O latency has a substantial effect on blocking execution. For example, with K=5, blocking execution increases from 0.402099 seconds at zero latency to 2.381219 seconds at 100 ms latency.

This demonstrates that snapshot writing can become a major part of the total execution time when each write takes longer.

### Effect of asynchronous queue size Q

Increasing Q allows more snapshot-writing tasks to remain pending simultaneously. This gives the simulation more opportunities to continue while previous snapshots are being written.

For K=5 and 100 ms latency:

- Q=1: 2.236197 seconds.
- Q=2: 1.133884 seconds.
- Q=4: 0.595375 seconds.

For K=10 and 100 ms latency:

- Q=1: 1.129200 seconds.
- Q=2: 0.591065 seconds.
- Q=4: 0.368392 seconds.

The results show that increasing Q significantly improves asynchronous performance when writing is slow. However, increasing Q does not always improve performance when I/O latency is low. Larger queues can introduce additional task and memory overhead.

### Memory considerations

The actual size of `Person` was verified using `sizeof(Person)` and is 8 bytes.

Each 300 × 300 grid therefore occupies:

\[
300 \times 300 \times 8 = 720,000 \text{ bytes}
\]

The approximate memory required for pending snapshot grid copies is:

| Q | Pending snapshot memory |
|---:|---:|
| 1 | 0.687 MiB |
| 2 | 1.373 MiB |
| 4 | 2.747 MiB |

These estimates cover only the copied grids held by pending snapshot tasks. They exclude the simulation's current and next grids, thread and future overhead, and other program memory.

Increasing Q improves the opportunity for overlapping I/O, but also increases the maximum memory occupied by pending grid copies. Therefore, Q should be selected by balancing execution time and memory usage.

### When does writing become the bottleneck?

Writing becomes a significant bottleneck when the artificial I/O latency is high and snapshots are generated frequently.

The K=5, 100 ms blocking configuration took 2.381219 seconds, compared with the no-snapshot baseline of 0.172488 seconds. This indicates that snapshot writing dominates the additional execution time.

Asynchronous writing reduces this overhead, especially with larger Q values. However, a small queue still causes substantial waiting because the simulation must wait when the queue becomes full and must wait for all remaining writes at the end.

### Conclusion

The experiment demonstrates that asynchronous snapshot writing can hide a substantial portion of I/O time by overlapping snapshot writes with simulation work.

The best observed hidden-I/O result was approximately 92.35% with K=5, 20 ms latency, and Q=4. At high latency, increasing Q from 1 to 4 substantially reduced total execution time.

However, larger Q values require more memory for copied grids. When I/O latency is low, increasing Q provides little benefit and may introduce unnecessary overhead.

Overall, asynchronous writing is most useful when snapshot writing is expensive enough to interfere with simulation execution, while an appropriate queue size helps balance performance and memory usage.

### Reproducibility

The D5 benchmark can be repeated using:

```bash
./scripts/run_d5.sh
```

The analysis and graphs can be regenerated using:

```bash
python3 scripts/plot_d5.py
```

The raw and summary CSV files and generated graph images are retained locally for the assignment submission. They are excluded from the GitHub repository according to the submission requirements.


## 15. Part E1 — Default Epidemiology Experiment

### Objective

This experiment studies how the pandemic evolves over time using the default epidemiological parameters specified in the assignment. It uses ten independent simulations with different deterministic random seeds.

### Experimental Configuration

| Parameter | Value |
|---|---:|
| Grid size | 1000 × 1000 |
| Initial population | 1,000,000 |
| Infection probability (beta) | 0.08 |
| Infectious period | 7 days |
| Mortality probability | 0.01 |
| Initially infected | 10 |
| Vaccination fraction | 0 |
| Mask factor | 1.0 |
| Lockdown factor | 0.3 |
| Lockdown activation threshold | 0.02 |
| Lockdown deactivation threshold | 0.005 |
| Independent simulations | 10 |
| Random seeds | 42–51 |

Each simulation continues until the number of infected people reaches zero.

### Methodology

Ten independent simulations were executed using seeds 42 through 51. Each simulation starts with a newly initialized 1000 × 1000 grid and uses the same epidemiological parameters.

Daily statistics are recorded for:

- Susceptible (S)
- Infected (I)
- Recovered (R)
- Vaccinated (V)
- Dead (D)
- Effective infection probability (beta_eff)

Individual daily results are stored in `results/csv/part_e1_daily.csv`.

The daily mean and population standard deviation for each population category are calculated across the ten runs. If a simulation finishes earlier than the others, its final population counts are carried forward for the remaining days. This ensures that all ten runs contribute to each daily average.

The aggregated results are stored in `results/csv/part_e1_summary.csv`.

### Experimental Results

All ten simulations completed successfully, with zero infected people remaining at the end of every run.

| Seed | Epidemic duration (days) |
|---:|---:|
| 42 | 1018 |
| 43 | 1141 |
| 44 | 1038 |
| 45 | 1110 |
| 46 | 999 |
| 47 | 1459 |
| 48 | 1264 |
| 49 | 1320 |
| 50 | 1174 |
| 51 | 1750 |

The shortest epidemic lasted 999 days, while the longest lasted 1750 days.

The final population counts varied between runs:

- Susceptible: 10,781–11,279
- Recovered: 978,698–979,454
- Dead: 9,729–10,143

### Graphs and Observations

Four graphs were generated from the aggregated daily results:

| Graph | File |
|---|---|
| Susceptible population | `results/graphs/part_e1_s.png` |
| Infected population | `results/graphs/part_e1_i.png` |
| Recovered population | `results/graphs/part_e1_r.png` |
| Dead population | `results/graphs/part_e1_d.png` |

Each graph displays the mean population across the ten simulations, with a shaded region representing one population standard deviation above and below the mean.

**Infected population:** The graph shows a clear epidemic wave. The average infected population rises rapidly from the initial ten cases and reaches a peak of approximately 12,000–12,200 people around day 350–375. It then declines gradually, approaching zero towards the end of the longest simulation.

The standard deviation band shows variation between the ten independent seeds. The epidemic duration also varies considerably between runs.

The results illustrate spatial epidemic spread: infection occurs through neighbouring cells rather than through uniform mixing of the entire population. This contributes to the gradual spread and long epidemic duration.

### Population Verification

The generated daily CSV data was checked programmatically.

- All ten seeds were present.
- Every daily record maintained a total population of exactly 1,000,000.
- Every simulation ended with zero infected people.
- The summary CSV contained 1,751 daily records, covering day 0 through day 1,750.

All verification checks passed successfully.

### Reproducibility

Run the E1 experiment using:

```bash
./build/pandemic --e1
```

Generate the four graphs using:

```bash
python3 scripts/plot_e1.py
```

The C++ implementation is in `include/epidemiology_runner.hpp`, and the plotting script is `scripts/plot_e1.py`.

The CSV data and generated graph images are retained locally for the assignment submission and excluded from the GitHub repository according to the submission requirements.



## 16. Part E2 — Effect of Infection Probability (Beta)

### Objective

Investigate how changing the infection probability (beta) affects the spread of the epidemic. The experiment identifies the range in which outbreaks change from small, short-lived events to large epidemics.

### Experimental Setup

- Grid size: 500 x 500 (250,000 people)
- Initially infected: 10
- Infectious period: 7 days
- Mortality probability: 0.01
- Vaccination fraction: 0.0
- Mask factor: 1.0
- Lockdown factor: 0.3
- Lockdown activation threshold: 0.02
- Lockdown deactivation threshold: 0.005
- Beta values: 0.01, 0.02, 0.03, 0.04, 0.06, 0.08
- Independent seeds per beta: 10 (seeds 42–51)
- Total simulations: 60

All parameters other than beta were kept constant. Each simulation continued until no infected people remained.

### Methodology

For each beta value, ten simulations were performed using different deterministic seeds.

The following metrics were recorded for every simulation:

- Peak infected population and the day of the peak.
- Total number of people infected during the epidemic.
- Total deaths.
- Number of days until the epidemic ended.

For every beta value, the mean and population standard deviation were calculated across the ten runs.

The total infected count excludes people vaccinated before the simulation. It is calculated as:

Total infected = population - final susceptible - final vaccinated

### Results

| Beta | Mean peak infected | SD peak infected | Mean total infected | SD total infected | Mean deaths | Mean duration (days) |
|---:|---:|---:|---:|---:|---:|---:|
| 0.01 | 14.9 | 2.59 | 18.0 | 4.00 | 0.2 | 18.4 |
| 0.02 | 22.5 | 3.67 | 48.8 | 11.21 | 0.3 | 33.7 |
| 0.03 | 40.6 | 8.32 | 228.5 | 71.80 | 2.1 | 84.5 |
| 0.04 | 483.6 | 107.24 | 70,874.7 | 22,817.91 | 713.4 | 2,793.1 |
| 0.06 | 4,582.6 | 511.06 | 237,676.6 | 1,299.74 | 2,373.6 | 860.6 |
| 0.08 | 5,193.8 | 158.71 | 236,809.5 | 4,781.44 | 2,318.4 | 734.8 |

### Graphs

The following graphs show the effect of beta on the epidemic:

1. `results/graphs/part_e2_peak_infected.png` — mean peak infected population with standard deviation.
2. `results/graphs/part_e2_total_infected.png` — mean total infected population with standard deviation.
3. `results/graphs/part_e2_duration.png` — mean epidemic duration with standard deviation.

### Observations and Interpretation

- At beta = 0.01 and 0.02, outbreaks remain small. The mean total infected populations are 18 and 48.8 people, respectively.
- At beta = 0.03, the mean total infected population increases to 228.5, but the outbreaks remain relatively limited.
- Between beta = 0.03 and 0.04, a substantial change occurs. Mean total infections increase from 228.5 to 70,874.7.
- At beta = 0.04, epidemic duration is highly variable, with a mean of 2,793.1 days and a standard deviation of 1,265.8 days.
- At beta = 0.06 and 0.08, the mean peak infected populations exceed 4,500 people, and approximately 237,000 people are infected in total.
- The mean epidemic duration at beta = 0.06 and 0.08 is shorter than at beta = 0.04, despite their higher peaks.

The results suggest that the transition from small outbreaks to large epidemics occurs between beta = 0.03 and 0.04 under the tested conditions. This is an experimentally observed range, not an exact theoretical threshold.

The variation between seeds also demonstrates the importance of using multiple independent runs rather than relying on a single simulation.

### Reproducibility

Run the experiment:

```bash
./build/pandemic --e2
```

Generate the graphs:

```bash
python3 scripts/plot_e2.py
```

Output files:

- `results/csv/part_e2_runs.csv`
- `results/csv/part_e2_summary.csv`
- Three PNG graphs in `results/graphs/`



## 17. Part E3 — Vaccination and Herd Immunity

### Objective

This experiment investigates how vaccination changes the spread of infection in the grid-based pandemic simulation. It estimates the vaccination level at which outbreaks become substantially smaller.

### Experimental setup

- Grid size: 500 × 500 (250,000 people)
- Vaccination levels: 0% to 90%, in increments of 10%
- Runs per vaccination level: 10
- Random seeds: 42–51
- Transmission probability (beta): 0.08
- Initially infected people: 10
- Infectious period: 7 days
- Mortality probability: 0.01
- Mask factor: 1.0
- Lockdown factor: 0.3
- Lockdown activation threshold: 0.02
- Lockdown deactivation threshold: 0.005

For each run, vaccination is performed before the initial infections are introduced. Each simulation continues until no infected people remain.

### Measurements

For every simulation, the program records:
- Peak number of simultaneously infected people.
- Day on which the infection peak occurs.
- Total number of people infected during the outbreak.
- Total deaths.
- Number of days until the outbreak ends.

The summary CSV reports the mean and population standard deviation for each measurement at every vaccination level.

### Results

| Vaccination | Mean peak infected | Mean total infected | Mean deaths |
|---:|---:|---:|---:|
| 0% | 5193.8 | 236809.5 | 2318.4 |
| 10% | 4754.3 | 218130.9 | 2161.6 |
| 20% | 3415.0 | 188936.9 | 1870.9 |
| 30% | 1543.4 | 136629.1 | 1351.5 |
| 40% | 100.8 | 1431.0 | 16.1 |
| 50% | 42.6 | 202.6 | 1.6 |
| 60% | 31.8 | 83.5 | 0.9 |
| 70% | 25.8 | 44.4 | 0.1 |
| 80% | 18.0 | 22.5 | 0.2 |
| 90% | 12.4 | 14.1 | 0.2 |

### Interpretation

Vaccination substantially reduces the spread of infection. The largest reduction occurs between 30% and 40% vaccination: mean total infections decrease from 136629.1 to 1431.0.

At 50% vaccination, mean total infections fall further to 202.6, compared with 236809.5 when no vaccination is used. Deaths also decrease considerably.

These results suggest that the transition to strongly suppressed outbreaks occurs between 30% and 50% vaccination under the tested grid settings. At 40%, outbreaks are greatly reduced but still occur. At 50% and above, outbreaks remain very small in these experiments.

This is an estimate for this particular grid model and parameter configuration, not a universal herd-immunity threshold. The model's local-neighbour infection mechanism and the tested random seeds influence the result.

### Graphs

The following graphs show the effect of vaccination:

- `results/graphs/part_e3_peak_infected.png`
- `results/graphs/part_e3_total_infected.png`
- `results/graphs/part_e3_total_deaths.png`

### Output files

- `results/csv/part_e3_runs.csv` — individual results for all 100 simulations.
- `results/csv/part_e3_summary.csv` — averages and population standard deviations.
- `scripts/plot_e3.py` — script used to generate the graphs.


## 18. Part E4 — Masks and Lockdown

### Objective

This experiment investigates how masks and lockdown measures affect the height and timing of the infection peak, the total number of infections, and the number of deaths.

### Experimental setup

- Grid size: 500 × 500 (250,000 people)
- Runs per setting: 10
- Random seeds: 42–51
- Transmission probability (beta): 0.08
- Initially infected people: 10
- Infectious period: 7 days
- Mortality probability: 0.01
- Vaccination level: 0%
- Lockdown activation threshold: 0.02
- Lockdown deactivation threshold: 0.005

Eight intervention settings were tested:

| Setting | Mask factor | Lockdown factor |
|---|---:|---:|
| Baseline (no intervention) | 1.0 | 1.0 |
| Mask 0.8 | 0.8 | 1.0 |
| Mask 0.6 | 0.6 | 1.0 |
| Mask 0.4 | 0.4 | 1.0 |
| Lockdown 0.7 | 1.0 | 0.7 |
| Lockdown 0.5 | 1.0 | 0.5 |
| Lockdown 0.3 | 1.0 | 0.3 |
| Mask 0.6 + Lockdown 0.3 | 0.6 | 0.3 |

This gives a total of 80 independent simulations. Each simulation continues until no infected people remain.

### Measurements

For every run, the program records:
- Peak number of simultaneously infected people.
- Day on which the infection peak occurs.
- Total number of people infected.
- Total deaths.
- Number of days until the outbreak ends.

The summary CSV reports the mean and population standard deviation for each measurement across the ten seeds.

### Results

| Setting | Mean peak infected | Mean peak day | Mean total infected | Mean deaths | Mean days |
|---|---:|---:|---:|---:|---:|
| Baseline | 6168.9 | 164.8 | 247153.9 | 2415.3 | 639.1 |
| Mask 0.8 | 4999.1 | 217.4 | 241425.1 | 2395.2 | 773.1 |
| Mask 0.6 | 2995.1 | 349.8 | 217588.6 | 2160.3 | 1256.5 |
| Mask 0.4 | 48.6 | 22.5 | 391.2 | 4.1 | 144.6 |
| Lockdown 0.7 | 5009.2 | 117.3 | 238853.6 | 2352.4 | 736.9 |
| Lockdown 0.5 | 5096.8 | 227.4 | 229565.5 | 2270.0 | 817.3 |
| Lockdown 0.3 | 5193.8 | 227.6 | 236809.5 | 2318.4 | 734.8 |
| Mask 0.6 + Lockdown 0.3 | 2995.1 | 349.8 | 217588.6 | 2160.3 | 1256.5 |

### Interpretation

The mask experiments show a strong reduction in the infection peak as the mask factor decreases. The baseline mean peak is 6168.9 infected people, compared with 4999.1 for mask factor 0.8 and 2995.1 for mask factor 0.6.

At mask factor 0.4, the outbreak is strongly suppressed: the mean peak falls to 48.6 people and mean total infections fall to 391.2. The peak also occurs much earlier, on average at day 22.5.

The lockdown-only experiments produce smaller changes in peak height than the mask experiments. Their effects on peak timing and total infections also vary across the tested settings and random seeds. For example, lockdown factor 0.7 has a mean peak day of 117.3, while factors 0.5 and 0.3 have mean peak days of 227.4 and 227.6.

The combined mask 0.6 and lockdown 0.3 setting produces exactly the same results as mask 0.6 alone. The reason is that the infected fraction in the mask 0.6 runs never reached the lockdown activation threshold of 2%. Therefore, lockdown was never activated in those runs.

Overall, these experiments show that reducing the transmission probability through masks can substantially suppress outbreaks. The measured effect of lockdown depends on when its activation threshold is reached and on the progression of each individual simulation.

### Graphs

The following graphs show the intervention effects. Error bars represent plus or minus one population standard deviation across the ten seeds.

- `results/graphs/part_e4_peak_infected.png` — mean peak infections.
- `results/graphs/part_e4_peak_day.png` — mean day of peak infection.
- `results/graphs/part_e4_total_infected.png` — mean total infections.

### Reproducibility

Run the E4 experiment:

```bash
./build/pandemic --e4
```

Generate the graphs:

```bash
python3 scripts/plot_e4.py
```

### Output files

- `results/csv/part_e4_runs.csv` — individual results for all 80 simulations.
- `results/csv/part_e4_summary.csv` — means and population standard deviations for all eight settings.
- `results/graphs/part_e4_peak_infected.png` — peak infection graph.
- `results/graphs/part_e4_peak_day.png` — peak timing graph.
- `results/graphs/part_e4_total_infected.png` — total infections graph.
- `scripts/plot_e4.py` — Python script used to generate the graphs.


## 19. Part E5 – Grid Model vs Mathematical SIRD Model

### Objective

Compare the spatial grid-based pandemic simulation with a standard mathematical SIRD model using similar parameters. The comparison examines the susceptible (S), infected (I), recovered (R), and dead (D) populations over time.

### Grid simulation

The grid results from Part E1 were reused. The experiment uses:

- Population: 1,000 × 1,000 = 1,000,000 people
- Initial infected: 10
- Infectious period: 7 days
- Mortality probability: 0.01
- Infection probability per infected neighbour: β = 0.08
- Mask factor: 1.0
- Lockdown factor: 0.3
- Lockdown activation threshold: 0.02
- Lockdown deactivation threshold: 0.005
- Random seeds: 42–51 (10 runs)

The daily mean and population standard deviation of S, I, R, and D were taken from the Part E1 summary CSV.

### Mathematical SIRD model

The mathematical model uses the following differential equations:

\[
\frac{dS}{dt}=-\beta_s\frac{SI}{P}
\]

\[
\frac{dI}{dt}=\beta_s\frac{SI}{P}-\gamma I
\]

\[
\frac{dR}{dt}=(1-\mu)\gamma I
\]

\[
\frac{dD}{dt}=\mu\gamma I
\]

where:

- \(P=1,000,000\) is the total population.
- \(\beta_s=0.64\) per day is the approximate transmission rate.
- \(\gamma=1/7\) per day is the removal rate.
- \(\mu=0.01\) is the mortality fraction.

The approximate transmission rate of 0.64 is based on eight possible Moore-neighbour contacts, each with infection probability 0.08. This is an approximation, not an exact conversion of the grid model's infection process.

The same lockdown thresholds and factor were applied to the mathematical model. The equations were solved numerically using fourth-order Runge–Kutta integration with a time step of 0.1 day. Results were recorded daily.

### Results

The comparison data was saved in:

`results/csv/part_e5_comparison.csv`

Four graphs were generated:

- `results/graphs/part_e5_s.png`
- `results/graphs/part_e5_i.png`
- `results/graphs/part_e5_r.png`
- `results/graphs/part_e5_d.png`

Each graph shows the grid model's mean across 10 runs, its ±1 standard deviation range, and the mathematical SIRD curve.

The grid ensemble ran for 1,750 days until no infected people remained. The mathematical SIRD model reached its stopping threshold after 952 days. The mathematical model therefore has constant final values in the comparison CSV after its integration stops.

### Discussion

The two models are not expected to produce identical epidemic curves.

1. **Spatial infection:** In the grid model, a person can only be infected by infected neighbours. The mathematical SIRD model assumes homogeneous mixing, so infection is represented through the population-wide term \(SI/P\).
2. **Randomness:** The grid model is stochastic. Its results vary with the random seed, which is why the graphs show the mean and standard deviation of 10 runs. The mathematical model is deterministic.
3. **Infectious period:** The grid model uses a fixed infectious period of seven days. The SIRD equations use a continuous removal rate \(\gamma=1/7\), which represents an exponential removal process rather than a fixed period.
4. **Approximate transmission rate:** The value \(\beta_s=0.64\) is only an approximate mapping from the eight possible neighbours. Local spatial correlations and the probability of infection from multiple neighbours make the grid transmission process different.
5. **Lockdown timing:** The models can cross the lockdown thresholds on different days because their infection curves differ. Consequently, the reduction in transmission may begin at different times.

Overall, the comparison demonstrates how spatial restrictions, stochastic behaviour, and different assumptions about infectious periods affect epidemic dynamics. The mathematical SIRD model provides a useful population-level approximation, while the grid model represents local transmission between neighbouring individuals.
