#!/usr/bin/env bash
# Runs the benchmark programs with different gc settings and prints a table per experiment.
# Usage: make bench && ./bench/run_bench.sh

BIN=build/bench/lispgc
if [ ! -x "$BIN" ]; then
    echo "error: $BIN not found, run make bench first" >&2
    exit 1
fi

# runs one program with the given flags and prints one row of the table
run() {
    prog=$1
    shift
    # the stats line goes to stderr, program output is thrown away
    stats=$("$BIN" "$@" "bench/$prog.scm" 2>&1 >/dev/null | grep '^stats:\|^error')
    if echo "$stats" | grep -q '^error'; then
        printf "%-8s %-62s %s\n" "$prog" "$*" "$(echo "$stats" | grep '^error' | head -1)"
        return
    fi
    gcs=$(echo "$stats" | sed 's/.*gcs=\([0-9]*\).*/\1/')
    peak=$(echo "$stats" | sed 's/.*peak_chunks=\([0-9]*\).*/\1/')
    final=$(echo "$stats" | sed 's/.*final_chunks=\([0-9]*\).*/\1/')
    ms=$(echo "$stats" | sed 's/.*gc_ms=\([0-9.]*\).*/\1/')
    printf "%-8s %-62s %6s %6s %6s %9s\n" "$prog" "$*" "$gcs" "$peak" "$final" "$ms"
}

header() {
    echo
    echo "=== $1"
    printf "%-8s %-62s %6s %6s %6s %9s\n" "program" "flags" "gcs" "peak" "final" "gc_ms"
}

# a fixed size heap (one chunk, no growth): smaller heaps closer to the live size mean more gcs
header "1. heap size vs number of gcs (fixed heap, no growth)"
for cells in 4096 6144 8192 16384 32768; do
    run live --chunk-cells $cells --max-chunks 1
done
for cells in 512 1024 4096 16384; do
    run churn --chunk-cells $cells --max-chunks 1
done

# lower grow threshold grows earlier: more memory, fewer gcs
header "2. grow threshold (memory vs number of gcs)"
for g in 0.5 0.75 0.9; do
    run live --chunk-cells 256 --grow-threshold $g
done

# shrinking gives memory back after the live data is dropped
header "3. shrinking after the live data is dropped"
run phases --chunk-cells 256 --shrink-threshold 0
for spare in 0 1 4; do
    run phases --chunk-cells 256 --shrink-threshold 0.25 --min-spare-chunks $spare
done
