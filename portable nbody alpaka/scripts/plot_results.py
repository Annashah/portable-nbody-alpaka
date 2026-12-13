#!/usr/bin/env python3
"""Plot achieved GFLOP/s per backend from results/raw/*.jsonl.

usage:
  python scripts/plot_results.py [--raw results/raw] [--out results/figures/throughput.png]
                                 [--peak-gflops 1300 --peak-label "RTX 4090 FP32 peak"]

Uses the median over repeated runs. Each line = one (backend, threads) configuration.
The optional peak line is for context only; look the number up for your hardware.
"""
import argparse
import glob
import json
import statistics
from collections import defaultdict
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt  # noqa: E402


def load(raw_dir: str):
    groups = defaultdict(list)
    for path in sorted(glob.glob(str(Path(raw_dir) / "*.jsonl"))):
        with open(path) as fh:
            for line in fh:
                line = line.strip()
                if not line:
                    continue
                r = json.loads(line)
                groups[(r["backend"], r["threads"], r["n"])].append(r["gflops"])
    return groups


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("--raw", default="results/raw")
    ap.add_argument("--out", default="results/figures/throughput.png")
    ap.add_argument("--peak-gflops", type=float, default=None)
    ap.add_argument("--peak-label", default="peak")
    args = ap.parse_args()

    groups = load(args.raw)
    if not groups:
        raise SystemExit(f"no .jsonl files found in {args.raw}")

    series = defaultdict(dict)  # (backend, threads) -> {n: median gflops}
    for (backend, threads, n), vals in groups.items():
        series[(backend, threads)][n] = statistics.median(vals)

    fig, ax = plt.subplots(figsize=(7, 4.5))
    for (backend, threads), pts in sorted(series.items()):
        ns = sorted(pts)
        label = backend if backend == "serial" else f"{backend} ({threads} thr)" if backend == "openmp" else backend
        ax.plot(ns, [pts[n] for n in ns], marker="o", label=label)
    if args.peak_gflops:
        ax.axhline(args.peak_gflops, color="k", linestyle="--", linewidth=1, label=args.peak_label)
    ax.set_xscale("log", base=2)
    ax.set_yscale("log")
    ax.set_xlabel("number of bodies N")
    ax.set_ylabel("GFLOP/s (20 flops per interaction)")
    ax.set_title("Direct N-body throughput (median of repeats)")
    ax.grid(True, which="both", alpha=0.3)
    ax.legend(fontsize=8)
    fig.tight_layout()
    Path(args.out).parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(args.out, dpi=150)
    print("saved", args.out)


if __name__ == "__main__":
    main()
