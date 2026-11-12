
import csv
from pathlib import Path

import matplotlib.pyplot as plt


INPUT_FILE = Path("results/csv/part_e5_comparison.csv")
OUTPUT_DIR = Path("results/graphs")

OUTPUT_DIR.mkdir(parents=True, exist_ok=True)

with INPUT_FILE.open("r", newline="") as file:
    rows = list(csv.DictReader(file))

days = [int(row["day"]) for row in rows]

compartments = [
    ("S", "Susceptible", "grid_mean_S", "grid_sd_S", "sird_S"),
    ("I", "Infected", "grid_mean_I", "grid_sd_I", "sird_I"),
    ("R", "Recovered", "grid_mean_R", "grid_sd_R", "sird_R"),
    ("D", "Dead", "grid_mean_D", "grid_sd_D", "sird_D"),
]

for code, label, mean_key, sd_key, sird_key in compartments:
    grid_mean = [float(row[mean_key]) for row in rows]
    grid_sd = [float(row[sd_key]) for row in rows]
    sird_values = [float(row[sird_key]) for row in rows]

    lower = [
        max(0.0, mean - sd)
        for mean, sd in zip(grid_mean, grid_sd)
    ]
    upper = [
        mean + sd
        for mean, sd in zip(grid_mean, grid_sd)
    ]

    plt.figure(figsize=(10, 6))

    plt.plot(
        days,
        grid_mean,
        label="Grid model (mean of 10 runs)",
        linewidth=2
    )

    plt.fill_between(
        days,
        lower,
        upper,
        alpha=0.2,
        label="Grid model ±1 SD"
    )

    plt.plot(
        days,
        sird_values,
        label="Mathematical SIRD model",
        linestyle="--",
        linewidth=2
    )

    plt.title(f"{label}: Grid Model vs Mathematical SIRD")
    plt.xlabel("Day")
    plt.ylabel("Number of people")
    plt.grid(True, alpha=0.3)
    plt.legend()
    plt.tight_layout()

    output_file = OUTPUT_DIR / f"part_e5_{code.lower()}.png"
    plt.savefig(output_file, dpi=150)
    plt.close()

    print(f"Saved: {output_file}")

print("All E5 graphs generated successfully.")
