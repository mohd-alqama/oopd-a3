
#!/usr/bin/env bash
set -euo pipefail

cd "$(dirname "$0")/.."

mkdir -p results/csv

OUTPUT="results/csv/part_d2_weak_scaling.csv"

echo "threads,repeat,elapsed_seconds" > "$OUTPUT"

THREAD_COUNTS=(1 2 4 8 16)
REPEATS=5

for threads in "${THREAD_COUNTS[@]}"; do
    for repeat in $(seq 1 "$REPEATS"); do
        echo "Running workers=$threads, repetition=$repeat/$REPEATS"

        result=$(
            ./build/pandemic \
                --weak-scaling \
                --threads "$threads" \
                --seed 42 \
                --beta 0.08 \
                --infectious-days 7 \
                --mu 0.01 \
                --initial-infected 10 \
                --vaccination 0 \
                --mask-factor 1 \
                --lockdown-factor 0.3 \
                --lockdown-on 0.02 \
                --lockdown-off 0.005
        )

        elapsed=$(
            printf '%s\n' "$result" |
            awk '/Elapsed time:/ {print $3}'
        )

        if [[ -z "$elapsed" ]]; then
            echo "ERROR: Could not read elapsed time."
            exit 1
        fi

        echo "$threads,$repeat,$elapsed" >> "$OUTPUT"
        echo "Elapsed: $elapsed seconds"
    done
done

echo
echo "All D2 measurements completed."
echo "Results saved to $OUTPUT"
