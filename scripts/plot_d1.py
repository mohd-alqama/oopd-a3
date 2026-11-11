import csv
import statistics
from pathlib import Path

import matplotlib.pyplot as plt


# Project paths
ROOT = Path(__file__).resolve().parent.parent
INPUT_FILE = ROOT / "results/csv/part_d1_strong_scaling.csv"
GRAPH_DIR = ROOT / "results/graphs"
SUMMARY_FILE = ROOT / "results/csv/part_d1_summary.csv"

GRAPH_DIR.mkdir(parents=True, exist_ok=True)


# Read raw benchmark measurements
measurements = {}

with INPUT_FILE.open("r", newline="") as file:
    reader = csv.DictReader(file)

    for row in reader:
        threads = int(row["threads"])
        elapsed = float(row["elapsed_seconds"])

        measurements.setdefault(threads, []).append(elapsed)


# Calculate median and spread
thread_counts = sorted(measurements)

baseline_time = statistics.median(measurements[1])

summary = []

for threads in thread_counts:
    times = measurements[threads]

    median_time = statistics.median(times)
    minimum_time = min(times)
    maximum_time = max(times)

    speedup = baseline_time / median_time
    efficiency = speedup / threads

    if threads == 1:
        karp_flatt = 0.0
    else:
        karp_flatt = (
            (1 / speedup) - (1 / threads)
        ) / (1 - (1 / threads))

    summary.append({
        "threads": threads,
        "runs": len(times),
        "median_seconds": median_time,
        "minimum_seconds": minimum_time,
        "maximum_seconds": maximum_time,
        "speedup": speedup,
        "efficiency": efficiency,
        "karp_flatt": karp_flatt,
    })


# Save calculated results
with SUMMARY_FILE.open("w", newline="") as file:
    fieldnames = [
        "threads",
        "runs",
        "median_seconds",
        "minimum_seconds",
        "maximum_seconds",
        "speedup",
        "efficiency",
        "karp_flatt",
    ]

    writer = csv.DictWriter(file, fieldnames=fieldnames)
    writer.writeheader()
    writer.writerows(summary)


# Print summary table
print("\nPart D1: Strong Scaling Results")
print("-" * 105)

print(
    f"{'Threads':>8} "
    f"{'Median (s)':>12} "
    f"{'Min (s)':>12} "
    f"{'Max (s)':>12} "
    f"{'Speedup':>10} "
    f"{'Efficiency':>12} "
    f"{'Karp-Flatt':>12}"
)

for row in summary:
    print(
        f"{row['threads']:>8} "
        f"{row['median_seconds']:>12.3f} "
        f"{row['minimum_seconds']:>12.3f} "
        f"{row['maximum_seconds']:>12.3f} "
        f"{row['speedup']:>10.3f} "
        f"{row['efficiency'] * 100:>11.2f}% "
        f"{row['karp_flatt']:>12.4f}"
    )


# Prepare graph data
threads = [row["threads"] for row in summary]
medians = [row["median_seconds"] for row in summary]

lower_errors = [
    row["median_seconds"] - row["minimum_seconds"]
    for row in summary
]

upper_errors = [
    row["maximum_seconds"] - row["median_seconds"]
    for row in summary
]


# Graph 1: Execution time
plt.figure()
plt.errorbar(
    threads,
    medians,
    yerr=[lower_errors, upper_errors],
    marker="o",
    capsize=5,
)
plt.xlabel("Number of worker threads")
plt.ylabel("Execution time (seconds)")
plt.title("D1: Strong Scaling - Execution Time")
plt.xticks(threads)
plt.grid(True)
plt.tight_layout()
plt.savefig(GRAPH_DIR / "part_d1_execution_time.png", dpi=300)
plt.close()


# Graph 2: Speedup
speedups = [row["speedup"] for row in summary]

plt.figure()
plt.plot(threads, speedups, marker="o", label="Measured speedup")
plt.plot(threads, threads, linestyle="--", label="Ideal speedup")
plt.xlabel("Number of worker threads")
plt.ylabel("Speedup")
plt.title("D1: Strong Scaling - Speedup")
plt.xticks(threads)
plt.grid(True)
plt.legend()
plt.tight_layout()
plt.savefig(GRAPH_DIR / "part_d1_speedup.png", dpi=300)
plt.close()


# Graph 3: Parallel efficiency
efficiencies = [row["efficiency"] * 100 for row in summary]

plt.figure()
plt.plot(threads, efficiencies, marker="o")
plt.axhline(100, linestyle="--", label="Ideal efficiency")
plt.xlabel("Number of worker threads")
plt.ylabel("Parallel efficiency (%)")
plt.title("D1: Strong Scaling - Efficiency")
plt.xticks(threads)
plt.grid(True)
plt.legend()
plt.tight_layout()
plt.savefig(GRAPH_DIR / "part_d1_efficiency.png", dpi=300)
plt.close()


# Graph 4: Karp-Flatt metric
karp_flatt_values = [
    row["karp_flatt"] for row in summary if row["threads"] > 1
]
karp_flatt_threads = [
    row["threads"] for row in summary if row["threads"] > 1
]

plt.figure()
plt.plot(karp_flatt_threads, karp_flatt_values, marker="o")
plt.xlabel("Number of worker threads")
plt.ylabel("Karp-Flatt metric")
plt.title("D1: Karp-Flatt Metric")
plt.xticks(karp_flatt_threads)
plt.grid(True)
plt.tight_layout()
plt.savefig(GRAPH_DIR / "part_d1_karp_flatt.png", dpi=300)
plt.close()


# Graph 5: Amdahl's Law comparison
# Estimate the serial fraction using the median Karp-Flatt value.
estimated_serial_fraction = statistics.median(karp_flatt_values)

amdahl_speedups = [
    1 / (
        estimated_serial_fraction
        + (1 - estimated_serial_fraction) / count
    )
    for count in threads
]

plt.figure()
plt.plot(threads, speedups, marker="o", label="Measured speedup")
plt.plot(
    threads,
    amdahl_speedups,
    marker="s",
    linestyle="--",
    label=f"Amdahl prediction (f={estimated_serial_fraction:.4f})",
)
plt.plot(threads, threads, linestyle=":", label="Ideal speedup")
plt.xlabel("Number of worker threads")
plt.ylabel("Speedup")
plt.title("D1: Measured Speedup vs Amdahl's Law")
plt.xticks(threads)
plt.grid(True)
plt.legend()
plt.tight_layout()
plt.savefig(GRAPH_DIR / "part_d1_amdahl.png", dpi=300)
plt.close()


print("\nSummary saved to:", SUMMARY_FILE)
print("Graphs saved in:", GRAPH_DIR)
