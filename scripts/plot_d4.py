
import csv
import os
import statistics
import matplotlib.pyplot as plt


INPUT_FILE = "results/csv/part_d4_parallelism.csv"
SUMMARY_FILE = "results/csv/part_d4_summary.csv"

TIME_GRAPH = "results/graphs/part_d4_total_time.png"
THROUGHPUT_GRAPH = "results/graphs/part_d4_runs_per_second.png"

EXPECTED_REPETITIONS = 5


def load_results(filename):
    results = {}

    with open(filename, "r", newline="") as file:
        reader = csv.DictReader(file)

        for row in reader:
            key = (
                int(row["concurrent_runs"]),
                int(row["threads_per_run"])
            )

            results.setdefault(key, []).append({
                "repeat": int(row["repeat"]),
                "completed_runs": int(row["completed_runs"]),
                "elapsed_seconds": float(row["elapsed_seconds"]),
                "runs_per_second": float(row["runs_per_second"])
            })

    return results


def calculate_summary(results):
    summary = []

    for allocation, measurements in sorted(results.items()):
        if len(measurements) != EXPECTED_REPETITIONS:
            raise ValueError(
                f"Allocation {allocation} has "
                f"{len(measurements)} repetitions; "
                f"expected {EXPECTED_REPETITIONS}."
            )

        times = [
            item["elapsed_seconds"]
            for item in measurements
        ]

        throughputs = [
            item["runs_per_second"]
            for item in measurements
        ]

        median_time = statistics.median(times)
        median_throughput = statistics.median(throughputs)

        summary.append({
            "concurrent_runs": allocation[0],
            "threads_per_run": allocation[1],
            "median_time": median_time,
            "minimum_time": min(times),
            "maximum_time": max(times),
            "time_spread": max(times) - min(times),
            "median_throughput": median_throughput,
            "minimum_throughput": min(throughputs),
            "maximum_throughput": max(throughputs),
            "throughput_spread": max(throughputs) - min(throughputs)
        })

    return summary


def write_summary(summary):
    fieldnames = [
        "concurrent_runs",
        "threads_per_run",
        "median_time",
        "minimum_time",
        "maximum_time",
        "time_spread",
        "median_throughput",
        "minimum_throughput",
        "maximum_throughput",
        "throughput_spread"
    ]

    with open(SUMMARY_FILE, "w", newline="") as file:
        writer = csv.DictWriter(file, fieldnames=fieldnames)
        writer.writeheader()

        for row in summary:
            writer.writerow(row)


def plot_total_time(summary):
    labels = [
        f'{row["concurrent_runs"]} x {row["threads_per_run"]}'
        for row in summary
    ]

    medians = [row["median_time"] for row in summary]
    minimums = [row["minimum_time"] for row in summary]
    maximums = [row["maximum_time"] for row in summary]

    lower_errors = [
        median - minimum
        for median, minimum in zip(medians, minimums)
    ]

    upper_errors = [
        maximum - median
        for median, maximum in zip(medians, maximums)
    ]

    plt.figure(figsize=(9, 5))
    plt.bar(labels, medians)
    plt.errorbar(
        labels,
        medians,
        yerr=[lower_errors, upper_errors],
        fmt="none",
        capsize=5
    )

    plt.xlabel("Concurrent runs x Threads per run")
    plt.ylabel("Total completion time (seconds)")
    plt.title("D4: Total Time for 32 Independent Simulations")
    plt.grid(axis="y", alpha=0.3)
    plt.tight_layout()
    plt.savefig(TIME_GRAPH, dpi=200)
    plt.close()


def plot_throughput(summary):
    labels = [
        f'{row["concurrent_runs"]} x {row["threads_per_run"]}'
        for row in summary
    ]

    medians = [row["median_throughput"] for row in summary]
    minimums = [row["minimum_throughput"] for row in summary]
    maximums = [row["maximum_throughput"] for row in summary]

    lower_errors = [
        median - minimum
        for median, minimum in zip(medians, minimums)
    ]

    upper_errors = [
        maximum - median
        for median, maximum in zip(medians, maximums)
    ]

    plt.figure(figsize=(9, 5))
    plt.bar(labels, medians)
    plt.errorbar(
        labels,
        medians,
        yerr=[lower_errors, upper_errors],
        fmt="none",
        capsize=5
    )

    plt.xlabel("Concurrent runs x Threads per run")
    plt.ylabel("Completed runs per second")
    plt.title("D4: Throughput of 32 Independent Simulations")
    plt.grid(axis="y", alpha=0.3)
    plt.tight_layout()
    plt.savefig(THROUGHPUT_GRAPH, dpi=200)
    plt.close()


def main():
    os.makedirs("results/csv", exist_ok=True)
    os.makedirs("results/graphs", exist_ok=True)

    if not os.path.exists(INPUT_FILE):
        raise FileNotFoundError(
            f"Raw D4 results not found: {INPUT_FILE}"
        )

    results = load_results(INPUT_FILE)
    summary = calculate_summary(results)

    if len(summary) != 4:
        raise ValueError(
            f"Expected 4 allocations, found {len(summary)}."
        )

    write_summary(summary)
    plot_total_time(summary)
    plot_throughput(summary)

    print("\nPart D4: Summary")
    print("-" * 90)

    print(
        f'{"R x T":<12}'
        f'{"Median (s)":>14}'
        f'{"Min (s)":>12}'
        f'{"Max (s)":>12}'
        f'{"Spread (s)":>14}'
        f'{"Runs/sec":>14}'
    )

    for row in summary:
        allocation = (
            f'{row["concurrent_runs"]} x '
            f'{row["threads_per_run"]}'
        )

        print(
            f'{allocation:<12}'
            f'{row["median_time"]:>14.4f}'
            f'{row["minimum_time"]:>12.4f}'
            f'{row["maximum_time"]:>12.4f}'
            f'{row["time_spread"]:>14.4f}'
            f'{row["median_throughput"]:>14.4f}'
        )

    best = max(
        summary,
        key=lambda row: row["median_throughput"]
    )

    print("\nBest allocation:")
    print(
        f'{best["concurrent_runs"]} runs x '
        f'{best["threads_per_run"]} threads per run'
    )

    print(f'Median throughput: {best["median_throughput"]:.4f} runs/second')

    print("\nFiles created:")
    print(SUMMARY_FILE)
    print(TIME_GRAPH)
    print(THROUGHPUT_GRAPH)


if __name__ == "__main__":
    main()
