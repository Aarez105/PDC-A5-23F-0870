"""End-to-end timing driver. Run from the repository root: python src/main.py

Workload: Option 1 — sum of n integers (1 through n).
The process pool receives contiguous ranges; each worker computes a partial sum.
Set PDC_QUICK=1 for a short smoke test; full assignment settings are the defaults.
"""
import csv
import multiprocessing as mp
import os
import statistics
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
RESULTS = os.path.join(ROOT, "results")
RAW = os.path.join(RESULTS, "raw_timings.csv")
WORKLOAD = "sum_1_to_n"

def partial_sum(bounds):
    start, stop = bounds  # half-open interval [start, stop)
    return sum(range(start, stop))

def serial_sum(n):
    return sum(range(1, n + 1))

def ranges_for(n, p):
    q, rem = divmod(n, p)
    ranges, start = [], 1
    for i in range(p):
        length = q + (1 if i < rem else 0)
        ranges.append((start, start + length))
        start += length
    return ranges

def parallel_sum(n, p):
    if p == 1:
        return serial_sum(n)
    with mp.Pool(processes=p) as pool:
        return sum(pool.map(partial_sum, ranges_for(n, p)))

def main():
    os.makedirs(RESULTS, exist_ok=True)
    quick = os.environ.get("PDC_QUICK") == "1"
    sizes = [100_000, 1_000_000] if quick else [10**6, 10**7, 10**8]
    process_counts = [1, 2] if quick else [1, 2, 4, 8]
    repeats = 2 if quick else 5
    rows = []

    for n in sizes:
        expected = n * (n + 1) // 2
        for p in process_counts:
            for run in range(1, repeats + 1):
                start = time.perf_counter()
                result = parallel_sum(n, p)
                elapsed = time.perf_counter() - start
                if result != expected:
                    raise RuntimeError(f"Incorrect result for n={n}, p={p}: {result}")
                rows.append({
                    "workload": WORKLOAD, "n": n, "p": p,
                    "run": run, "time_sec": f"{elapsed:.9f}"
                })
                print(f"n={n:,}, p={p}, run={run}/{repeats}, time={elapsed:.6f}s, PASS")

    with open(RAW, "w", newline="", encoding="utf-8") as f:
        writer = csv.DictWriter(f, fieldnames=["workload", "n", "p", "run", "time_sec"])
        writer.writeheader()
        writer.writerows(rows)

    print(f"\\nRaw measurements saved to {RAW}")
    print("Median execution times (seconds):")
    for n in sizes:
        for p in process_counts:
            vals = [float(r["time_sec"]) for r in rows if r["n"] == n and r["p"] == p]
            print(f"n={n:,}, p={p}: {statistics.median(vals):.6f}")

    from metrics import compute_metrics
    compute_metrics()
    from plot import main as make_plots
    make_plots()

if __name__ == "__main__":
    mp.freeze_support()  # Required for safe multiprocessing startup on Windows.
    main()
