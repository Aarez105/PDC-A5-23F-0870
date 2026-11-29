"""Generate the required performance plots from results/metrics.csv."""
import csv
import os
from collections import defaultdict
import matplotlib.pyplot as plt

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
INPUT = os.path.join(ROOT, "results", "metrics.csv")
FIG = os.path.join(ROOT, "figures")

def load_rows():
    with open(INPUT, newline="", encoding="utf-8") as f:
        return list(csv.DictReader(f))

def grouped(rows, metric):
    data = defaultdict(list)
    for r in rows:
        data[int(r["n"])].append((int(r["p"]), float(r[metric])))
    for n in data:
        data[n].sort()
    return data

def plot_line(data, metric, ylabel, filename, title, ideal=False):
    fig, ax = plt.subplots(figsize=(8, 5))
    for n, points in sorted(data.items()):
        ps, vals = zip(*points)
        ax.plot(ps, vals, marker="o", label=f"n={n:,}")
    if ideal:
        ps = sorted({p for points in data.values() for p, _ in points})
        ax.plot(ps, ps, linestyle="--", color="black", label="Ideal linear speedup")
    ax.set_title(title)
    ax.set_xlabel("Number of processes (p)")
    ax.set_ylabel(ylabel)
    ax.grid(True, alpha=0.3)
    ax.legend()
    fig.tight_layout()
    fig.savefig(os.path.join(FIG, filename), dpi=160)
    plt.close(fig)

def main():
    os.makedirs(FIG, exist_ok=True)
    rows = load_rows()
    plot_line(grouped(rows, "T_P_sec"), "T_P_sec", "Execution time (seconds)",
              "execution_time_vs_p.png", "Execution Time vs. Process Count")
    plot_line(grouped(rows, "speedup"), "speedup", "Speedup (dimensionless)",
              "speedup_vs_p.png", "Speedup vs. Process Count", ideal=True)
    plot_line(grouped(rows, "efficiency"), "efficiency", "Efficiency (dimensionless)",
              "efficiency_vs_p.png", "Efficiency vs. Process Count")
    plot_line(grouped(rows, "overhead_sec"), "overhead_sec", "Total overhead (seconds)",
              "overhead_vs_p.png", "Total Overhead vs. Process Count")

    # Dashboard containing the four required plots.
    fig, axes = plt.subplots(2, 2, figsize=(12, 9))
    specs = [
        ("T_P_sec", "Execution time (seconds)", "Execution Time"),
        ("speedup", "Speedup (dimensionless)", "Speedup"),
        ("efficiency", "Efficiency (dimensionless)", "Efficiency"),
        ("overhead_sec", "Overhead (seconds)", "Total Overhead"),
    ]
    for ax, (metric, ylabel, title) in zip(axes.flat, specs):
        data = grouped(rows, metric)
        for n, points in sorted(data.items()):
            ps, vals = zip(*points)
            ax.plot(ps, vals, marker="o", label=f"n={n:,}")
        if metric == "speedup":
            ps = sorted({int(r["p"]) for r in rows})
            ax.plot(ps, ps, linestyle="--", color="black", label="Ideal")
        ax.set_title(title)
        ax.set_xlabel("Number of processes (p)")
        ax.set_ylabel(ylabel)
        ax.grid(True, alpha=0.3)
        ax.legend(fontsize=8)
    fig.suptitle("Parallel Performance Dashboard")
    fig.tight_layout()
    fig.savefig(os.path.join(FIG, "performance_dashboard.png"), dpi=160)
    plt.close(fig)
    print(f"Plots saved in: {FIG}")

if __name__ == "__main__":
    main()
