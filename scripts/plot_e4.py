import csv
import os
import matplotlib.pyplot as plt

INPUT_FILE = "results/csv/part_e4_summary.csv"
OUTPUT_DIR = "results/graphs"

os.makedirs(OUTPUT_DIR, exist_ok=True)

with open(INPUT_FILE, newline="") as file:
    rows = list(csv.DictReader(file))

settings = [row["setting"] for row in rows]

def plot_metric(mean_column, sd_column, ylabel, title, filename):
    means = [float(row[mean_column]) for row in rows]
    deviations = [float(row[sd_column]) for row in rows]

    plt.figure(figsize=(11, 6))
    plt.errorbar(
        range(len(settings)),
        means,
        yerr=deviations,
        marker="o",
        capsize=5
    )

    plt.xticks(range(len(settings)), settings, rotation=30, ha="right")
    plt.ylabel(ylabel)
    plt.title(title)
    plt.grid(True, axis="y", linestyle="--", alpha=0.5)
    plt.tight_layout()

    output_path = os.path.join(OUTPUT_DIR, filename)
    plt.savefig(output_path, dpi=300)
    plt.close()

    print(f"Saved {output_path}")


plot_metric(
    "mean_peak_infected",
    "sd_peak_infected",
    "Peak infected people",
    "E4: Intervention Effect on Peak Infections",
    "part_e4_peak_infected.png"
)

plot_metric(
    "mean_peak_day",
    "sd_peak_day",
    "Day of peak infection",
    "E4: Intervention Effect on Peak Timing",
    "part_e4_peak_day.png"
)

plot_metric(
    "mean_total_infected",
    "sd_total_infected",
    "Total infected people",
    "E4: Intervention Effect on Total Infections",
    "part_e4_total_infected.png"
)
