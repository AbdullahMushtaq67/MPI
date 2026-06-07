#!/usr/bin/env python3
"""
generate_dataset.py
Generates a large text dataset for the MapReduce word count demo,
and a log file for the log analysis extension.
Also runs timing benchmarks and prints a performance table.

Usage:
    python3 generate_dataset.py
"""

import random
import time
import os
import subprocess
import sys

# ── Word pool ────────────────────────────────────────────────────────────────
WORDS = [
    "distributed", "computing", "parallel", "cluster", "node", "master",
    "worker", "process", "thread", "memory", "bandwidth", "latency",
    "network", "socket", "message", "passing", "interface", "reduce",
    "mapper", "reducer", "shuffle", "sort", "partition", "fault",
    "tolerance", "scalability", "throughput", "efficiency", "speedup",
    "amdahl", "gustafson", "synchronization", "barrier", "broadcast",
    "scatter", "gather", "allreduce", "pipeline", "task", "data",
    "hadoop", "spark", "mapreduce", "framework", "performance", "metric",
    "algorithm", "optimization", "load", "balance", "overhead", "cost"
]

LOG_LEVELS = ["INFO", "WARN", "ERROR"]
LOG_MESSAGES = {
    "INFO":  ["Server started", "Connection established", "Request processed",
              "Task completed", "Checkpoint saved", "Worker joined cluster"],
    "WARN":  ["High memory usage", "Slow response detected", "Retrying connection",
              "Queue nearly full", "Disk usage above 80%"],
    "ERROR": ["Connection refused", "Out of memory", "Timeout exceeded",
              "Worker crashed", "Disk full", "Segmentation fault"]
}

def generate_text(num_words: int, filename: str):
    """Generate a large text file with random words."""
    print(f"Generating {num_words:,} word text file → {filename}")
    with open(filename, "w") as f:
        line = []
        for i in range(num_words):
            line.append(random.choice(WORDS))
            if len(line) == 15:
                f.write(" ".join(line) + "\n")
                line = []
        if line:
            f.write(" ".join(line) + "\n")
    size = os.path.getsize(filename)
    print(f"  Done — {size:,} bytes ({size/1024:.1f} KB)")

def generate_log(num_lines: int, filename: str):
    """Generate a realistic log file for log analysis mode."""
    print(f"Generating {num_lines:,} line log file → {filename}")
    with open(filename, "w") as f:
        for i in range(num_lines):
            level = random.choices(LOG_LEVELS, weights=[70, 20, 10])[0]
            msg   = random.choice(LOG_MESSAGES[level])
            ts    = f"2026-06-{random.randint(1,30):02d} {random.randint(0,23):02d}:{random.randint(0,59):02d}:{random.randint(0,59):02d}"
            f.write(f"[{ts}] [{level}] {msg}\n")
    size = os.path.getsize(filename)
    print(f"  Done — {size:,} bytes ({size/1024:.1f} KB)\n")

def run_benchmark():
    """
    Runs the MPI program with 2, 4, 6, 8 processes and prints timing.
    Requires the binary to be compiled first.
    """
    binary = "./mapreduce"
    if not os.path.exists(binary):
        print("Binary not found. Compile first:\n  mpic++ -O2 -o mapreduce src/mapreduce_mpi.cpp")
        return

    process_counts = [2, 3, 4, 6, 8]
    results = []

    print("\n=== Benchmark: Word Count (input_large.txt) ===")
    print(f"{'Processes':<12} {'Time (s)':<12} {'Speedup':<10} {'Efficiency'}")
    print("-" * 48)

    base_time = None
    for np in process_counts:
        cmd = ["mpirun", "--oversubscribe", f"-np", str(np), binary, "input_large.txt"]
        start = time.time()
        try:
            subprocess.run(cmd, capture_output=True, timeout=120)
            elapsed = time.time() - start
        except Exception as e:
            elapsed = float("nan")

        if base_time is None:
            base_time = elapsed

        speedup    = base_time / elapsed if elapsed > 0 else float("nan")
        efficiency = speedup / (np - 1)  # workers only
        results.append((np, elapsed, speedup, efficiency))
        print(f"{np:<12} {elapsed:<12.4f} {speedup:<10.3f} {efficiency:.3f}")

    return results

if __name__ == "__main__":
    # Generate datasets
    random.seed(42)
    generate_text(50_000,  "input.txt")         # small  ~300 KB
    generate_text(500_000, "input_large.txt")   # large  ~3 MB
    generate_log(20_000,   "input_log.txt")     # log file

    print("\nDatasets ready.")
    print("Compile with:  mpic++ -O2 -o mapreduce src/mapreduce_mpi.cpp")
    print("Run word count:  mpirun -np 4 ./mapreduce input_large.txt")
    print("Run log analysis: mpirun -np 4 ./mapreduce input_log.txt --log")

    if "--benchmark" in sys.argv:
        run_benchmark()
