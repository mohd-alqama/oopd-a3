
import csv
import os
import matplotlib.pyplot as plt


INPUT_FILE = "results/csv/part_e3_summary.csv"
OUTPUT_DIR = "results/graphs"

os.makedirs(OUTPUT_DIR, exist_ok=True)

vaccination = []
peak_infected = []
total_infected = []
total_deaths = []

with open(INPUT_FILE, "r", newline="") as file:
    reader = csv.DictReader(file)

    for row in reader:
        vaccination.append(float(row["vaccination"]) * 100)
        peak_infected.append(float(row["mean_peak_infected"]))
        total_infected.append(float(row["mean_total_infected"]))
        total_deaths.append(float(row["mean_total_deaths"]))


def create_plot(y_values, title, ylabel, filename):
    plt.figure(figsize=(9, 6))

    plt.plot(
        vaccination,
        y_values,
        marker="o",
        linewidth=2
    )

    plt.title(title)
    plt.xlabel("Vaccination level (%)")
    plt.ylabel(ylabel)
    plt.xticks(vaccination)
    plt.grid(True, alpha=0.3)
    plt.tight_layout()

    output_path = os.path.join(OUTPUT_DIR, filename)
    plt.savefig(output_path, dpi=150)
    plt.close()

    print(f"Saved: {output_path}")


create_plot(
    peak_infected,
    "Vaccination vs Mean Peak Infections",
    "Mean peak infected people",
    "part_e3_peak_infected.png"
)

create_plot(
    total_infected,
    "Vaccination vs Mean Total Infections",
    "Mean total infected people",
    "part_e3_total_infected.png"
)

create_plot(
    total_deaths,
    "Vaccination vs Mean Total Deaths",
    "Mean total deaths",
    "part_e3_total_deaths.png"
)

print("\nAll E3 graphs created successfully.")
