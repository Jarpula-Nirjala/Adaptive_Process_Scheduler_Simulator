#!/usr/bin/env python3
"""Generate experiment_report.md from benchmark CSV."""

import os
from datetime import datetime

import pandas as pd

SCHEDULER_ORDER = ["FCFS", "RoundRobin", "Priority", "MLFQ", "ABAS"]


def load_and_aggregate(csv_path):
    df = pd.read_csv(csv_path)
    return (
        df.groupby(["scheduler", "num_processes", "num_cores", "workload"], observed=False)
        .agg(
            avg_turnaround=("avg_turnaround", "mean"),
            avg_waiting=("avg_waiting", "mean"),
            cpu_utilization=("cpu_utilization", "mean"),
            context_switches=("context_switches", "mean"),
            throughput=("throughput", "mean"),
        )
        .reset_index()
    )


def scheduler_section(agg, scheduler):
    sub = agg[agg["scheduler"] == scheduler]
    if sub.empty:
        return f"## {scheduler}\n\nNo data available.\n\n"

    overall = sub.mean(numeric_only=True)
    mixed = sub[sub["workload"] == "mixed"].mean(numeric_only=True)

    lines = [
        f"## {scheduler}",
        "",
        f"- **Avg turnaround (all configs):** {overall['avg_turnaround']:.2f} ms",
        f"- **Avg waiting (all configs):** {overall['avg_waiting']:.2f} ms",
        f"- **Avg CPU utilization:** {overall['cpu_utilization']:.2f}%",
        f"- **Avg context switches:** {overall['context_switches']:.0f}",
        f"- **Avg throughput:** {overall['throughput']:.4f} processes/ms",
        "",
        f"On **mixed workloads**, average waiting time is {mixed['avg_waiting']:.2f} ms "
        f"with {mixed['context_switches']:.0f} context switches.",
        "",
    ]
    return "\n".join(lines) + "\n"


def abas_highlights(agg):
    mixed = agg[agg["workload"] == "mixed"]
    if mixed.empty:
        return "No mixed-workload data for ABAS comparison.\n"

    by_sched = mixed.groupby("scheduler", observed=False).mean(numeric_only=True)
    abas = by_sched.loc["ABAS"]
    lines = ["## ABAS Performance Highlights", ""]

    for metric, label, lower_better in [
        ("avg_waiting", "waiting time", True),
        ("context_switches", "context switches", True),
        ("avg_turnaround", "turnaround time", True),
        ("throughput", "throughput", False),
    ]:
        if metric not in by_sched.columns:
            continue
        best_sched = (
            by_sched[metric].idxmin() if lower_better else by_sched[metric].idxmax()
        )
        abas_val = abas[metric]
        best_val = by_sched.loc[best_sched, metric]
        if best_sched == "ABAS":
            lines.append(
                f"- ABAS achieves the **best mixed-workload {label}** "
                f"({abas_val:.4f}) among all schedulers."
            )
        else:
            diff_pct = abs(abas_val - best_val) / best_val * 100 if best_val else 0
            lines.append(
                f"- For mixed-workload {label}, ABAS ({abas_val:.4f}) trails "
                f"{best_sched} ({best_val:.4f}) by ~{diff_pct:.1f}%."
            )

    lines.extend(
        [
            "",
            "### Limitations",
            "",
            "ABAS incurs overhead when tracking burst history and recomputing adaptive "
            "quanta on every scheduling decision. For workloads dominated by very short "
            "bursts (2–4 ms), the adaptation cost can approach the useful CPU time, "
            "similar to how DTS exhibits delegation overhead on short critical sections. "
            "In such cases, fixed-quantum schedulers like Round Robin may remain competitive.",
            "",
        ]
    )
    return "\n".join(lines)


def main():
    root = os.path.dirname(os.path.abspath(__file__))
    csv_path = os.path.join(root, "results", "benchmark_results.csv")
    report_path = os.path.join(root, "results", "experiment_report.md")

    if not os.path.isfile(csv_path):
        print(f"ERROR: {csv_path} not found.")
        raise SystemExit(1)

    agg = load_and_aggregate(csv_path)

    summary = agg.groupby("scheduler", observed=False).mean(numeric_only=True).reset_index()
    summary["scheduler"] = pd.Categorical(
        summary["scheduler"], categories=SCHEDULER_ORDER, ordered=True
    )
    summary = summary.sort_values("scheduler")

    lines = [
        "# ABAS Experiment Report",
        "",
        f"Generated: {datetime.now().strftime('%Y-%m-%d %H:%M:%S')}",
        "",
        "## Summary",
        "",
        "| Scheduler | Avg Turnaround (ms) | Avg Waiting (ms) | CPU Util (%) | "
        "Context Switches | Throughput |",
        "|-----------|--------------------:|-----------------:|-------------:|"
        "-----------------:|-----------:|",
    ]

    for _, row in summary.iterrows():
        lines.append(
            f"| {row['scheduler']} | {row['avg_turnaround']:.2f} | "
            f"{row['avg_waiting']:.2f} | {row['cpu_utilization']:.2f} | "
            f"{row['context_switches']:.0f} | {row['throughput']:.4f} |"
        )

    lines.extend(["", "## Per-Scheduler Analysis", ""])

    for sched in SCHEDULER_ORDER:
        lines.append(scheduler_section(agg, sched))

    lines.append(abas_highlights(agg))

    lines.extend(
        [
            "## Methodology",
            "",
            "- Schedulers: FCFS, Round Robin (4 ms), Priority (preemptive), "
            "MLFQ (3 levels), ABAS",
            "- Process counts: 10, 50, 100, 200",
            "- Simulated cores: 1, 2, 4, 8",
            "- Workloads: CPU-bound (20–100 ms), I/O-bound (2–10 ms), Mixed",
            "- 5 repeats per configuration; results averaged",
            "",
        ]
    )

    with open(report_path, "w", encoding="utf-8") as f:
        f.write("\n".join(lines))

    print(f"Report written to {report_path}")


if __name__ == "__main__":
    main()
