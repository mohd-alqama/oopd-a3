#!/usr/bin/env bash

set -euo pipefail

cd "$(dirname "$0")/.."

echo "========================================"
echo "Part D3: Chunking and Partitioning"
echo "========================================"

# Ensure the benchmark executable exists.
if [[ ! -x build/pandemic ]]; then
    echo "Error: build/pandemic not found."
    echo "Please run: make"
    exit 1
fi

mkdir -p results/csv results/graphs

echo
echo "D3.1: Chunk Count Benchmark"
./build/pandemic --d3 --d3-experiment chunks

echo
echo "D3.2: Partition Strategy Benchmark"
./build/pandemic --d3 --d3-experiment partitions

echo
echo "D3.3: Threading Model Benchmark"
./build/pandemic --d3 --d3-experiment models

echo
echo "========================================"
echo "All D3 experiments completed."
echo "========================================"

echo
echo "Generating D3 summaries and graphs..."
python3 scripts/plot_d3.py

echo
echo "D3 experiment workflow completed successfully."
