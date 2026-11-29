"""Compute performance metrics from results/raw_timings.csv."""
import csv
import os
import statistics
from collections import defaultdict

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
RAW = os.path.join(ROOT, "results", "raw_timings.csv")
OUT = os.path.join(ROOT, "results", "metrics.csv")

def compute_metrics():
    grouped = defaultdict(list)
    with open(RAW, newline="", encoding="utf-8") as f:
        for row in csv.DictReader(f):
            grouped[(row["workload"], int(row["n"]), int(row["p"]))].append(float(row["time_sec"]))

    serial = {}
    for (workload, n, p), times in grouped.items():
        if p == 1:
            serial[(workload, n)] = statistics.median(times)

    rows = []
    for (workload, n, p), times in sorted(grouped.items()):
        tp = statistics.median(times)
        ts = serial.get((workload, n))
        if ts is None:
            raise ValueError(f"Missing p=1 baseline for workload={workload}, n={n}")
        speedup = ts / tp if tp else 0.0
        efficiency = speedup / p if p else 0.0
        cost = p * tp
        overhead = cost - ts
        serial_fraction = 0.0 if p == 1 else (1.0 / speedup - 1.0 / p) / (1.0 - 1.0 / p) if speedup else float("inf")
        rows.append({
            "workload": workload, "n": n, "p": p,
            "T_S_sec": ts, "T_P_sec": tp, "speedup": speedup,
            "efficiency": efficiency, "cost_sec": cost,
            "overhead_sec": overhead, "serial_fraction": serial_fraction
        })

    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    fields = list(rows[0].keys()) if rows else []
    with open(OUT, "w", newline="", encoding="utf-8") as f:
        writer = csv.DictWriter(f, fieldnames=fields)
        writer.writeheader()
        writer.writerows(rows)

    print("\\nPERFORMANCE METRICS (median of 5 runs)")
    print(f"{'n':>10} {'p':>3} {'T_S(s)':>10} {'T_P(s)':>10} {'Speedup':>9} {'Eff.':>8} {'Cost(s)':>10} {'Overhead':>10} {'Serial f':>9}")
    for r in rows:
        print(f"{r['n']:>10} {r['p']:>3} {r['T_S_sec']:>10.4f} {r['T_P_sec']:>10.4f} "
              f"{r['speedup']:>9.3f} {r['efficiency']:>8.3f} {r['cost_sec']:>10.4f} "
              f"{r['overhead_sec']:>10.4f} {r['serial_fraction']:>9.3f}")
    return rows

if __name__ == "__main__":
    compute_metrics()
