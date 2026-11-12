
import csv
import os

import matplotlib.pyplot as plt


INPUT_FILE = "results/csv/part_e2_summary.csv"
OUTPUT_DIRECTORY = "results/graphs"

os.makedirs(OUTPUT_DIRECTORY, exist_ok=True)

beta_values = []

metrics = {
    "peak_infected": {
        "mean": [],
        "sd": [],
        "title": "Mean Peak Infected Population vs Infection Probability",
        "ylabel": "Peak Infected People",
        "filename": "part_e2_peak_infected.png",
    },
    "total_infected": {
        "mean": [],
        "sd": [],
        "title": "Mean Total Infected Population vs Infection Probability",
        "ylabel": "Total Infected People",
        "filename": "part_e2_total_infected.png",
    },
    "days": {
        "mean": [],
        "sd": [],
        "title": "Mean Epidemic Duration vs Infection Probability",
        "ylabel": "Epidemic Duration (Days)",
        "filename": "part_e2_duration.png",
    },
}

# Read averages and standard deviations from the summary CSV.
with open(INPUT_FILE, newline="") as file:
    reader = csv.DictReader(file)

    for row in reader:
        beta_values.append(float(row["beta"]))

        metrics["peak_infected"]["mean"].append(
            float(row["mean_peak_infected"])
        )
        metrics["peak_infected"]["sd"].append(
            float(row["sd_peak_infected"])
        )

        metrics["total_infected"]["mean"].append(
            float(row["mean_total_infected"])
        )
        metrics["total_infected"]["sd"].append(
            float(row["sd_total_infected"])
        )

        metrics["days"]["mean"].append(
            float(row["mean_days"])
        )
        metrics["days"]["sd"].append(
            float(row["sd_days"])
        )

# Create one graph for each metric.
for metric in metrics.values():
    means = metric["mean"]
    standard_deviations = metric["sd"]

    lower = [
        max(0, mean - sd)
        for mean, sd in zip(means, standard_deviations)
    ]

    upper = [
        mean + sd
        for mean, sd in zip(means, standard_deviations)
    ]

    plt.figure(figsize=(11, 6))

    plt.errorbar(
        beta_values,
        means,
        yerr=standard_deviations,
        marker="o",
        capsize=5,
        linewidth=2,
        label="Mean ± 1 standard deviation"
    )

    plt.fill_between(
        beta_values,
        lower,
        upper,
        alpha=0.15
    )

    plt.title(f"Part E2: {metric['title']}")
    plt.xlabel("Infection Probability (Beta)")
    plt.ylabel(metric["ylabel"])
    plt.xticks(beta_values)
    plt.grid(True, alpha=0.3)
    plt.legend()
    plt.tight_layout()

    output_file = (
        f"{OUTPUT_DIRECTORY}/{metric['filename']}"
    )

    plt.savefig(output_file, dpi=300)
    plt.close()

    print(f"Saved: {output_file}")

print("\nAll E2 graphs created successfully.")
