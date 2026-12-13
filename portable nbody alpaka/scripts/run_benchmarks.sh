#!/usr/bin/env bash
# Run every available backend over several problem sizes and append JSON lines to results/raw/.
#
#   ./scripts/run_benchmarks.sh
#   SIZES="2048 8192" REPEATS=3 THREADS="1 4" BUILD=build ./scripts/run_benchmarks.sh
#
# Output: results/raw/<hostname>_<timestamp>.jsonl  (one JSON object per run).
# Run it on every machine you want to compare (laptop, rented GPU) and commit the files.
set -euo pipefail

BUILD="${BUILD:-build}"
REPEATS="${REPEATS:-5}"
STEPS="${STEPS:-10}"
SIZES="${SIZES:-1024 2048 4096 8192 16384}"
THREADS="${THREADS:-1 2 4 8}"
OUT="${OUT:-results/raw/$(hostname)_$(date +%Y%m%d_%H%M%S).jsonl}"

mkdir -p "$(dirname "$OUT")"
echo "writing to $OUT"

run() {  # run <exe> <n>   (energy check is skipped: it is O(N^2) on the host and not timed)
  local exe="$1" n="$2"
  for _ in $(seq "$REPEATS"); do
    "$exe" --n "$n" --steps "$STEPS" --no-energy >> "$OUT"
  done
}

for n in $SIZES; do
  if [[ -x "$BUILD/nbody_serial" ]]; then
    run "$BUILD/nbody_serial" "$n"
  fi
  if [[ -x "$BUILD/nbody_openmp" ]]; then
    for t in $THREADS; do
      OMP_NUM_THREADS="$t" run "$BUILD/nbody_openmp" "$n"
    done
  fi
  # GPU backends: the CUDA and alpaka stubs exit with status 1 until you implement them,
  # so only run them once they work.
  for exe in nbody_cuda nbody_alpaka; do
    if [[ -x "$BUILD/$exe" && "${RUN_GPU:-0}" == "1" ]]; then
      run "$BUILD/$exe" "$n"
    fi
  done
done

echo "done: $(wc -l < "$OUT") runs recorded"
