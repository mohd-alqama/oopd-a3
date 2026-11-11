import csv
import statistics
from collections import defaultdict
from pathlib import Path

import matplotlib.pyplot as plt

ROOT = Path(__file__).resolve().parent.parent
CSV_DIR = ROOT / "results" / "csv"
GRAPH_DIR = ROOT / "results" / "graphs"
REPETITIONS = 5

GRAPH_DIR.mkdir(parents=True, exist_ok=True)


def read_csv(filename):
    with (CSV_DIR / filename).open(newline="") as file:
        return list(csv.DictReader(file))


def summarize(rows, key_function):
    groups = defaultdict(list)

    for row in rows:
        groups[key_function(row)].append(
            float(row["elapsed_seconds"])
        )

    result = {}

    for key, values in groups.items():
        if len(values) != REPETITIONS:
            raise ValueError(
                f"{key}: expected {REPETITIONS} measurements, "
                f"found {len(values)}"
            )

        result[key] = {
            "median": statistics.median(values),
            "min": min(values),
            "max": max(values),
            "spread": max(values) - min(values),
        }

    return result


def error_values(summary, keys):
    medians = [summary[k]["median"] for k in keys]
    lower = [summary[k]["median"] - summary[k]["min"] for k in keys]
    upper = [summary[k]["max"] - summary[k]["median"] for k in keys]
    return medians, [lower, upper]


def plot_chunks(rows):
    summary = summarize(rows, lambda r: int(r["chunks"]))
    keys = sorted(summary)
    medians, errors = error_values(summary, keys)

    plt.figure(figsize=(8, 5))
    plt.errorbar(keys, medians, yerr=errors, marker="o", capsize=5)
    plt.xlabel("Number of chunks")
    plt.ylabel("Median execution time (seconds)")
    plt.title("D3.1: Chunk Count Benchmark")
    plt.xticks(keys)
    plt.grid(True, alpha=0.3)
    plt.tight_layout()
    plt.savefig(GRAPH_DIR / "part_d3_chunks.png", dpi=300)
    plt.close()

    print("\nD3.1 Chunk Count")
    for key in keys:
        print(
            f"{key:4d}: median={summary[key]['median']:.6f}s, "
            f"spread={summary[key]['spread']:.6f}s"
        )

    print("Best chunk count:", min(keys, key=lambda k: summary[k]["median"]))
    return summary


def plot_partitions(rows):
    summary = summarize(rows, lambda r: r["strategy"])
    keys = ["row-strips", "blocks", "interleaved"]
    medians, errors = error_values(summary, keys)

    plt.figure(figsize=(8, 5))
    plt.bar(keys, medians)
    plt.errorbar(keys, medians, yerr=errors, fmt="none", capsize=5)
    plt.xlabel("Partitioning strategy")
    plt.ylabel("Median execution time (seconds)")
    plt.title("D3.2: Partition Strategy Benchmark")
    plt.grid(True, axis="y", alpha=0.3)
    plt.tight_layout()
    plt.savefig(GRAPH_DIR / "part_d3_partitions.png", dpi=300)
    plt.close()

    print("\nD3.2 Partition Strategies")
    for key in keys:
        print(
            f"{key:12s}: median={summary[key]['median']:.6f}s, "
            f"spread={summary[key]['spread']:.6f}s"
        )

    print("Fastest strategy:", min(keys, key=lambda k: summary[k]["median"]))
    return summary


def plot_models(rows):
    summary = summarize(
        rows, lambda r: (int(r["grid_size"]), r["model"])
    )
    sizes = sorted({key[0] for key in summary})
    models = ["sequential", "thread-per-day", "thread-pool"]

    plt.figure(figsize=(9, 5))

    for model in models:
        medians = [summary[(size, model)]["median"] for size in sizes]
        minimums = [summary[(size, model)]["min"] for size in sizes]
        maximums = [summary[(size, model)]["max"] for size in sizes]

        plt.plot(sizes, medians, marker="o", label=model)
        plt.fill_between(sizes, minimums, maximums, alpha=0.12)

    plt.xlabel("Grid size (N × N)")
    plt.ylabel("Median execution time (seconds)")
    plt.title("D3.3: Threading Model Benchmark")
    plt.legend()
    plt.grid(True, alpha=0.3)
    plt.tight_layout()
    plt.savefig(GRAPH_DIR / "part_d3_models.png", dpi=300)
    plt.close()

    print("\nD3.3 Threading Models")
    print(f"{'Grid':>6} | {'Sequential':>12} | {'Thread/day':>12} | {'Thread pool':>12}")

    for size in sizes:
        values = [summary[(size, model)]["median"] for model in models]
        print(
            f"{size:6d} | {values[0]:12.6f} | "
            f"{values[1]:12.6f} | {values[2]:12.6f}"
        )

    print("\nSmallest tested grid where parallel execution beats sequential:")
    for model in models[1:]:
        faster = [
            size for size in sizes
            if summary[(size, model)]["median"]
            < summary[(size, "sequential")]["median"]
        ]
        print(f"{model}: {min(faster)} x {min(faster)}" if faster else f"{model}: none")

    return summary


def save_summary(summaries):
    output = CSV_DIR / "part_d3_summary.csv"

    with output.open("w", newline="") as file:
        writer = csv.writer(file)
        writer.writerow([
            "experiment", "group", "median_seconds",
            "minimum_seconds", "maximum_seconds", "spread_seconds"
        ])

        for experiment, summary in summaries.items():
            for key, values in summary.items():
                writer.writerow([
                    experiment,
                    key,
                    f"{values['median']:.6f}",
                    f"{values['min']:.6f}",
                    f"{values['max']:.6f}",
                    f"{values['spread']:.6f}",
                ])

    print(f"\nSummary saved to: {output.relative_to(ROOT)}")


def main():
    chunks = read_csv("part_d3_chunks.csv")
    partitions = read_csv("part_d3_partitions.csv")
    models = read_csv("part_d3_models.csv")

    summaries = {
        "chunks": plot_chunks(chunks),
        "partitions": plot_partitions(partitions),
        "models": plot_models(models),
    }

    save_summary(summaries)
    print("Graphs saved in results/graphs/")


if __name__ == "__main__":
    main()
