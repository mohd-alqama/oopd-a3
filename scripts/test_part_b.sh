
#!/bin/bash

set -e

cd "$(dirname "$0")/.."

PROGRAM="./build/pandemic"
CSV_DIR="results/csv"

THREAD_COUNTS=(1 2 3 4 7 8 16)
STRATEGIES=("row-strips" "blocks" "interleaved")

mkdir -p "$CSV_DIR"

echo "Building simulation..."
make

echo "Generating sequential reference..."

"$PROGRAM" \
    --size 10 \
    --days 5 \
    --fixed-days \
    --seed 42 \
    --mode sequential \
    --output "$CSV_DIR/part_b_full_reference.csv" \
    > /dev/null

REFERENCE="$CSV_DIR/part_b_full_reference.csv"

PASS_COUNT=0

# Test thread-per-day modes.
for mode in thread-per-day thread-blocks thread-interleaved; do
    for threads in "${THREAD_COUNTS[@]}"; do

        OUTPUT="$CSV_DIR/part_b_${mode}_${threads}.csv"

        echo "Testing $mode with $threads threads..."

        "$PROGRAM" \
            --size 10 \
            --days 5 \
            --fixed-days \
            --seed 42 \
            --mode "$mode" \
            --threads "$threads" \
            --chunks 7 \
            --output "$OUTPUT" \
            > /dev/null

        if diff -q "$REFERENCE" "$OUTPUT" > /dev/null; then
            echo "PASS"
            ((PASS_COUNT += 1))
        else
            echo "FAIL: $mode with $threads threads"
            exit 1
        fi

    done
done

# Test persistent thread-pool modes.
for strategy in "${STRATEGIES[@]}"; do
    for threads in "${THREAD_COUNTS[@]}"; do

        OUTPUT="$CSV_DIR/part_b_pool_${strategy}_${threads}.csv"

        echo "Testing thread-pool ($strategy) with $threads workers..."

        "$PROGRAM" \
            --size 10 \
            --days 5 \
            --fixed-days \
            --seed 42 \
            --mode thread-pool \
            --threads "$threads" \
            --chunks 7 \
            --strategy "$strategy" \
            --output "$OUTPUT" \
            > /dev/null

        if diff -q "$REFERENCE" "$OUTPUT" > /dev/null; then
            echo "PASS"
            ((PASS_COUNT += 1))
        else
            echo "FAIL: thread-pool ($strategy) with $threads workers"
            exit 1
        fi

    done
done

echo
echo "All $PASS_COUNT Part B tests passed!"
