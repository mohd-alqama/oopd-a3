
#!/usr/bin/env python3

import csv
import statistics
from collections import defaultdict
from pathlib import Path

import matplotlib.pyplot as plt


ROOT = Path(__file__).resolve().parent.parent
INPUT = ROOT / "results/csv/part_d5_snapshot_io.csv"
SUMMARY = ROOT / "results/csv/part_d5_summary.csv"
GRAPH_DIR = ROOT / "results/graphs"

GRID_SIZE = 300
PERSON_SIZE_BYTES = 8
REPETITIONS = 5


def read_results():
    groups = defaultdict(list)

    with INPUT.open(newline="") as file:
        reader = csv.DictReader(file)

        for row in reader:
            key = (
                row["mode"],
                int(row["snapshot_interval"]),
                int(row["io_latency_ms"]),
                int(row["max_pending_writes"]),
            )

            groups[key].append({
                "elapsed": float(row["elapsed_seconds"]),
                "snapshots": int(row["snapshots_written"]),
                "failed": int(row["failed_writes"]),
            })

    return groups


def median(values):
    return statistics.median(values)


def spread(values):
    return max(values) - min(values)


def summarize(groups):
    summary = {}

    for key, measurements in groups.items():
        if len(measurements) != REPETITIONS:
            raise ValueError(
                f"{key}: expected {REPETITIONS} repetitions, "
                f"found {len(measurements)}"
            )

        if any(item["failed"] != 0 for item in measurements):
            raise ValueError(f"Snapshot write failure found in {key}")

        if len({item["snapshots"] for item in measurements}) != 1:
            raise ValueError(f"Inconsistent snapshot counts in {key}")

        times = [item["elapsed"] for item in measurements]

        summary[key] = {
            "median": median(times),
            "minimum": min(times),
            "maximum": max(times),
            "spread": spread(times),
            "snapshots": measurements[0]["snapshots"],
        }

    return summary


def write_summary(summary, baseline):
    fields = [
        "mode",
        "snapshot_interval",
        "io_latency_ms",
        "max_pending_writes",
        "snapshots",
        "median_seconds",
        "minimum_seconds",
        "maximum_seconds",
        "spread_seconds",
        "hidden_io_percent",
        "estimated_pending_memory_mb",
    ]

    with SUMMARY.open("w", newline="") as file:
        writer = csv.DictWriter(file, fieldnames=fields)
        writer.writeheader()

        for key in sorted(summary):
            mode, interval, latency, queue_size = key
            result = summary[key]

            hidden = ""

            if mode == "async":
                blocking = summary[
                    ("blocking", interval, latency, 0)
                ]["median"]

                denominator = blocking - baseline

                if denominator > 0:
                    hidden = (
                        (blocking - result["median"])
                        / denominator
                        * 100
                    )

            estimated_memory = ""

            if mode == "async":
                bytes_per_grid = (
                    GRID_SIZE * GRID_SIZE * PERSON_SIZE_BYTES
                )

                estimated_memory = (
                    bytes_per_grid * queue_size / (1024 * 1024)
                )

            writer.writerow({
                "mode": mode,
                "snapshot_interval": interval,
                "io_latency_ms": latency,
                "max_pending_writes": queue_size,
                "snapshots": result["snapshots"],
                "median_seconds": f'{result["median"]:.6f}',
                "minimum_seconds": f'{result["minimum"]:.6f}',
                "maximum_seconds": f'{result["maximum"]:.6f}',
                "spread_seconds": f'{result["spread"]:.6f}',
                "hidden_io_percent": (
                    f"{hidden:.2f}" if hidden != "" else ""
                ),
                "estimated_pending_memory_mb": (
                    f"{estimated_memory:.3f}"
                    if estimated_memory != "" else ""
                ),
            })


def plot_time_comparison(summary, baseline):
    for interval in (5, 10):
        for latency in (0, 20, 100):
            labels = [
                "No snapshots",
                "Blocking",
                "Async Q=1",
                "Async Q=2",
                "Async Q=4",
            ]

            values = [baseline]

            values.append(
                summary[
                    ("blocking", interval, latency, 0)
                ]["median"]
            )

            for queue_size in (1, 2, 4):
                values.append(
                    summary[
                        ("async", interval, latency, queue_size)
                    ]["median"]
                )

            plt.figure(figsize=(8, 5))
            plt.bar(labels, values)
            plt.ylabel("Median total time (seconds)")
            plt.xlabel("Snapshot mode")
            plt.title(
                f"D5 total time: K={interval}, "
                f"I/O latency={latency} ms"
            )
            plt.xticks(rotation=15)
            plt.tight_layout()

            output = (
                GRAPH_DIR
                / f"part_d5_time_K{interval}_L{latency}.png"
            )

            plt.savefig(output, dpi=150)
            plt.close()


def plot_hidden_io(summary, baseline):
    for interval in (5, 10):
        plt.figure(figsize=(8, 5))

        for latency in (0, 20, 100):
            values = []

            for queue_size in (1, 2, 4):
                blocking = summary[
                    ("blocking", interval, latency, 0)
                ]["median"]

                asynchronous = summary[
                    ("async", interval, latency, queue_size)
                ]["median"]

                denominator = blocking - baseline

                hidden = (
                    (blocking - asynchronous) / denominator * 100
                    if denominator > 0 else 0
                )

                values.append(hidden)

            plt.plot(
                [1, 2, 4],
                values,
                marker="o",
                label=f"{latency} ms latency",
            )

        plt.xlabel("Maximum pending writes (Q)")
        plt.ylabel("Estimated I/O time hidden (%)")
        plt.title(f"Asynchronous I/O overlap, K={interval}")
        plt.xticks([1, 2, 4])
        plt.legend()
        plt.grid(True)
        plt.tight_layout()

        plt.savefig(
            GRAPH_DIR / f"part_d5_hidden_io_K{interval}.png",
            dpi=150,
        )

        plt.close()


def plot_queue_effect(summary):
    plt.figure(figsize=(8, 5))

    for interval in (5, 10):
        for latency in (20, 100):
            values = [
                summary[
                    ("async", interval, latency, queue_size)
                ]["median"]
                for queue_size in (1, 2, 4)
            ]

            plt.plot(
                [1, 2, 4],
                values,
                marker="o",
                label=f"K={interval}, latency={latency} ms",
            )

    plt.xlabel("Maximum pending writes (Q)")
    plt.ylabel("Median total time (seconds)")
    plt.title("Effect of asynchronous queue size")
    plt.xticks([1, 2, 4])
    plt.legend()
    plt.grid(True)
    plt.tight_layout()

    plt.savefig(
        GRAPH_DIR / "part_d5_queue_effect.png",
        dpi=150,
    )

    plt.close()


def main():
    if not INPUT.exists():
        raise FileNotFoundError(
            f"Missing benchmark CSV: {INPUT}"
        )

    GRAPH_DIR.mkdir(parents=True, exist_ok=True)

    groups = read_results()

    # 1 baseline + 6 blocking + 18 asynchronous configurations.
    expected_configurations = 25

    if len(groups) != expected_configurations:
        raise ValueError(
            f"Expected {expected_configurations} configurations, "
            f"found {len(groups)}"
        )

    summary = summarize(groups)

    baseline = summary[("none", 0, 0, 0)]["median"]

    write_summary(summary, baseline)

    print("\nD5 median results")
    print("-" * 90)

    print(
        f"{'Mode':<10} {'K':>3} {'Latency':>8} "
        f"{'Q':>3} {'Median (s)':>12} {'Spread (s)':>12}"
    )

    for key in sorted(summary):
        mode, interval, latency, queue_size = key
        result = summary[key]

        print(
            f"{mode:<10} {interval:>3} {latency:>8} "
            f"{queue_size:>3} {result['median']:>12.6f} "
            f"{result['spread']:>12.6f}"
        )

    print(
        f"\nNo-snapshot baseline: {baseline:.6f} seconds"
    )

    plot_time_comparison(summary, baseline)
    plot_hidden_io(summary, baseline)
    plot_queue_effect(summary)

    print(f"\nSummary CSV: {SUMMARY.relative_to(ROOT)}")
    print(
        f"Graphs saved in: {GRAPH_DIR.relative_to(ROOT)}"
    )


if __name__ == "__main__":
    main()
