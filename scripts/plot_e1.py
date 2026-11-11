
import csv
import os

import matplotlib.pyplot as plt


INPUT_FILE = "results/csv/part_e1_summary.csv"
OUTPUT_DIRECTORY = "results/graphs"

os.makedirs(OUTPUT_DIRECTORY, exist_ok=True)

days = []
data = {
    "S": {"mean": [], "sd": []},
    "I": {"mean": [], "sd": []},
    "R": {"mean": [], "sd": []},
    "D": {"mean": [], "sd": []},
}

# Read the daily averages and standard deviations.
with open(INPUT_FILE, newline="") as file:
    reader = csv.DictReader(file)

    for row in reader:
        days.append(int(row["day"]))

        for compartment in ["S", "I", "R", "D"]:
            data[compartment]["mean"].append(
                float(row[f"mean_{compartment}"])
            )
            data[compartment]["sd"].append(
                float(row[f"sd_{compartment}"])
            )

# Plot S, I, R and D in separate graphs.
compartment_names = {
    "S": "Susceptible",
    "I": "Infected",
    "R": "Recovered",
    "D": "Dead",
}

for compartment in ["S", "I", "R", "D"]:
    means = data[compartment]["mean"]
    standard_deviations = data[compartment]["sd"]

    lower = [
        max(0, mean - sd)
        for mean, sd in zip(means, standard_deviations)
    ]

    upper = [
        mean + sd
        for mean, sd in zip(means, standard_deviations)
    ]

    plt.figure(figsize=(11, 6))

    plt.plot(
        days,
        means,
        label=f"Mean {compartment_names[compartment]}",
        linewidth=2
    )

    plt.fill_between(
        days,
        lower,
        upper,
        alpha=0.2,
        label="Mean ± 1 standard deviation"
    )

    plt.title(
        f"Part E1: {compartment_names[compartment]} Population Over Time"
    )
    plt.xlabel("Day")
    plt.ylabel("Number of People")
    plt.grid(True, alpha=0.3)
    plt.legend()
    plt.tight_layout()

    output_file = (
        f"{OUTPUT_DIRECTORY}/part_e1_{compartment.lower()}.png"
    )

    plt.savefig(output_file, dpi=300)
    plt.close()

    print(f"Saved: {output_file}")

print("\nAll E1 graphs created successfully.")
