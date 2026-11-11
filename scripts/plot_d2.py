
import csv
import statistics
from pathlib import Path

import matplotlib.pyplot as plt


# Project paths
ROOT = Path(__file__).resolve().parent.parent
INPUT_FILE = ROOT / "results/csv/part_d2_weak_scaling.csv"
SUMMARY_FILE = ROOT / "results/csv/part_d2_summary.csv"
GRAPH_DIR = ROOT / "results/graphs"

# Grid dimensions used in the D2 experiment
GRID_SIZES = {
    1: 1000,
    2: 1414,
    4: 2000,
    8: 2828,
    16: 4000,
}

# Read raw measurements
measurements = {}

with INPUT_FILE.open("r", newline="") as file:
    reader = csv.DictReader(file)

    for row in reader:
        threads = int(row["threads"])
        elapsed = float(row["elapsed_seconds"])

        measurements.setdefault(threads, []).append(elapsed)

# Check that every worker count has five measurements
expected_threads = [1, 2, 4, 8, 16]

for threads in expected_threads:
    if threads not in measurements:
        raise ValueError(f"Missing measurements for {threads} workers.")

    if len(measurements[threads]) != 5:
        raise ValueError(
            f"Expected 5 measurements for {threads} workers, "
            f"found {len(measurements[threads])}."
        )

# Calculate medians and spread
baseline_time = statistics.median(measurements[1])
summary = []

for threads in expected_threads:
    times = measurements[threads]

    median_time = statistics.median(times)
    minimum_time = min(times)
    maximum_time = max(times)

    # Weak-scaling efficiency relative to the one-worker baseline.
    efficiency = baseline_time / median_time * 100.0

    # Convert the timing spread into an efficiency range.
    efficiency_low = baseline_time / maximum_time * 100.0
    efficiency_high = baseline_time / minimum_time * 100.0

    grid_size = GRID_SIZES[threads]
    total_cells = grid_size * grid_size
    cells_per_worker = total_cells / threads

    summary.append({
        "threads": threads,
        "grid_size": grid_size,
        "total_cells": total_cells,
        "cells_per_worker": cells_per_worker,
        "median_seconds": median_time,
        "min_seconds": minimum_time,
        "max_seconds": maximum_time,
        "efficiency_percent": efficiency,
        "efficiency_min_percent": efficiency_low,
        "efficiency_max_percent": efficiency_high,
    })

# Save summary CSV
GRAPH_DIR.mkdir(parents=True, exist_ok=True)

with SUMMARY_FILE.open("w", newline="") as file:
    fieldnames = list(summary[0].keys())
    writer = csv.DictWriter(file, fieldnames=fieldnames)

    writer.writeheader()
    writer.writerows(summary)

# Print results
print("Part D2: Weak Scaling Results")
print(f"One-worker baseline median: {baseline_time:.6f} seconds")
print()

print(
    f"{'Workers':>7} {'Grid':>12} {'Median (s)':>12} "
    f"{'Min (s)':>10} {'Max (s)':>10} {'Efficiency':>12}"
)

for result in summary:
    grid = (
        f"{result['grid_size']}x"
        f"{result['grid_size']}"
    )

    print(
        f"{result['threads']:>7} "
        f"{grid:>12} "
        f"{result['median_seconds']:>12.3f} "
        f"{result['min_seconds']:>10.3f} "
        f"{result['max_seconds']:>10.3f} "
        f"{result['efficiency_percent']:>11.2f}%"
    )

# Prepare efficiency graph
threads = [row["threads"] for row in summary]
efficiencies = [
    row["efficiency_percent"] for row in summary
]

# Asymmetric error bars represent the observed min/max timing spread.
lower_errors = [
    row["efficiency_percent"] - row["efficiency_min_percent"]
    for row in summary
]

upper_errors = [
    row["efficiency_max_percent"] - row["efficiency_percent"]
    for row in summary
]

plt.figure(figsize=(9, 6))

plt.errorbar(
    threads,
    efficiencies,
    yerr=[lower_errors, upper_errors],
    marker="o",
    capsize=5,
    linewidth=2,
    label="Measured weak-scaling efficiency"
)

plt.axhline(
    y=100,
    linestyle="--",
    linewidth=1.5,
    label="Ideal weak scaling (100%)"
)

plt.xlabel("Number of worker threads")
plt.ylabel("Weak-scaling efficiency (%)")
plt.title("Part D2: Weak Scaling Efficiency")
plt.xticks(threads)
plt.grid(True, alpha=0.3)
plt.legend()
plt.tight_layout()

output_graph = GRAPH_DIR / "part_d2_weak_scaling_efficiency.png"
plt.savefig(output_graph, dpi=300)
plt.close()

print()
print(f"Summary CSV saved to: {SUMMARY_FILE}")
print(f"Efficiency graph saved to: {output_graph}")
