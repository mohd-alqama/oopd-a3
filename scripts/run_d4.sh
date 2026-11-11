
#!/bin/bash

set -e

cd ~/oopd-a3

echo "=========================================="
echo "Part D4: Across-Run Parallelism Benchmark"
echo "=========================================="

# Make sure the program is built.
make

# Ensure the CSV output directory exists.
mkdir -p results/csv

# Run all D4 experiments.
./build/pandemic --d4

echo
echo "D4 benchmark execution finished."
echo "Raw results: results/csv/part_d4_parallelism.csv"
