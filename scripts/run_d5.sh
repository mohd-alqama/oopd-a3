
#!/usr/bin/env bash
set -euo pipefail

cd "$HOME/oopd-a3"

echo "Building the D5 benchmark..."
make

echo
echo "Running Part D5 snapshot I/O benchmark..."
./build/pandemic --d5

echo
echo "D5 benchmark finished."
echo "Raw results: results/csv/part_d5_snapshot_io.csv"
