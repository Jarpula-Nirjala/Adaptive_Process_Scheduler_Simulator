#!/usr/bin/env python3
"""Generate benchmark plots from CSV results."""

import os

import matplotlib.pyplot as plt
import pandas as pd
import seaborn as sns

SCHEDULER_ORDER = ["FCFS", "RoundRobin", "Priority", "MLFQ", "ABAS"]
SCHEDULER_COLORS = {
    "FCFS": "#4C72B0",
    "RoundRobin": "#DD8452",
    "Priority": "#55A868",
    "MLFQ": "#C44E52",
    "ABAS": "#8172B3",
}


def load_data(csv_path):
    df = pd.read_csv(csv_path)
    df["scheduler"] = pd.Categorical(df["scheduler"], categories=SCHEDULER_ORDER, ordered=True)
    return df


def aggregate(df):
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


def plot_turnaround(agg, plots_dir):
    subset = agg[agg["workload"] == "mixed"].groupby(
        ["scheduler", "num_processes"], observed=False
    ).mean(numeric_only=True).reset_index()

    fig, ax = plt.subplots(figsize=(10, 6))
    sns.barplot(
        data=subset,
        x="num_processes",
        y="avg_turnaround",
        hue="scheduler",
        hue_order=SCHEDULER_ORDER,
        palette=SCHEDULER_COLORS,
        ax=ax,
    )
    ax.set_title("Average Turnaround Time (Mixed Workload)")
    ax.set_xlabel("Number of Processes")
    ax.set_ylabel("Avg Turnaround (ms)")
    ax.legend(title="Scheduler")
    fig.tight_layout()
    fig.savefig(os.path.join(plots_dir, "turnaround_time.png"), dpi=150)
    plt.close(fig)


def plot_waiting(agg, plots_dir):
    subset = agg[agg["workload"] == "mixed"].groupby(
        ["scheduler", "num_processes"], observed=False
    ).mean(numeric_only=True).reset_index()

    fig, ax = plt.subplots(figsize=(10, 6))
    sns.barplot(
        data=subset,
        x="num_processes",
        y="avg_waiting",
        hue="scheduler",
        hue_order=SCHEDULER_ORDER,
        palette=SCHEDULER_COLORS,
        ax=ax,
    )
    ax.set_title("Average Waiting Time (Mixed Workload)")
    ax.set_xlabel("Number of Processes")
    ax.set_ylabel("Avg Waiting (ms)")
    ax.legend(title="Scheduler")
    fig.tight_layout()
    fig.savefig(os.path.join(plots_dir, "waiting_time.png"), dpi=150)
    plt.close(fig)


def plot_cpu_utilization(agg, plots_dir):
    subset = agg[agg["workload"] == "mixed"].groupby(
        ["scheduler", "num_processes"], observed=False
    ).mean(numeric_only=True).reset_index()

    fig, ax = plt.subplots(figsize=(10, 6))
    for sched in SCHEDULER_ORDER:
        data = subset[subset["scheduler"] == sched]
        ax.plot(
            data["num_processes"],
            data["cpu_utilization"],
            marker="o",
            label=sched,
            color=SCHEDULER_COLORS[sched],
        )
    ax.set_title("CPU Utilization vs Process Count (Mixed Workload)")
    ax.set_xlabel("Number of Processes")
    ax.set_ylabel("CPU Utilization (%)")
    ax.legend(title="Scheduler")
    ax.grid(True, alpha=0.3)
    fig.tight_layout()
    fig.savefig(os.path.join(plots_dir, "cpu_utilization.png"), dpi=150)
    plt.close(fig)


def plot_context_switches(agg, plots_dir):
    subset = (
        agg.groupby("scheduler", observed=False)["context_switches"]
        .mean()
        .reset_index()
    )
    subset["scheduler"] = pd.Categorical(
        subset["scheduler"], categories=SCHEDULER_ORDER, ordered=True
    )
    subset = subset.sort_values("scheduler")

    fig, ax = plt.subplots(figsize=(10, 6))
    colors = [SCHEDULER_COLORS[s] for s in subset["scheduler"]]
    ax.bar(subset["scheduler"], subset["context_switches"], color=colors)
    ax.set_title("Average Context Switches per Run")
    ax.set_xlabel("Scheduler")
    ax.set_ylabel("Context Switches")
    fig.tight_layout()
    fig.savefig(os.path.join(plots_dir, "context_switches.png"), dpi=150)
    plt.close(fig)


def plot_throughput(agg, plots_dir):
    subset = agg[agg["workload"] == "mixed"].groupby(
        ["scheduler", "num_processes"], observed=False
    ).mean(numeric_only=True).reset_index()

    fig, ax = plt.subplots(figsize=(10, 6))
    for sched in SCHEDULER_ORDER:
        data = subset[subset["scheduler"] == sched]
        ax.plot(
            data["num_processes"],
            data["throughput"],
            marker="o",
            label=sched,
            color=SCHEDULER_COLORS[sched],
        )
    ax.set_title("Throughput vs Process Count (Mixed Workload)")
    ax.set_xlabel("Number of Processes")
    ax.set_ylabel("Throughput (processes/ms)")
    ax.legend(title="Scheduler")
    ax.grid(True, alpha=0.3)
    fig.tight_layout()
    fig.savefig(os.path.join(plots_dir, "throughput.png"), dpi=150)
    plt.close(fig)


def main():
    root = os.path.dirname(os.path.abspath(__file__))
    csv_path = os.path.join(root, "results", "benchmark_results.csv")
    plots_dir = os.path.join(root, "plots")
    os.makedirs(plots_dir, exist_ok=True)

    try:
        sns.set_theme(style="seaborn-v0_8-darkgrid")
    except ValueError:
        sns.set_theme(style="darkgrid")

    if not os.path.isfile(csv_path):
        print(f"ERROR: {csv_path} not found. Run the benchmark first.")
        raise SystemExit(1)

    df = load_data(csv_path)
    agg = aggregate(df)

    plot_turnaround(agg, plots_dir)
    plot_waiting(agg, plots_dir)
    plot_cpu_utilization(agg, plots_dir)
    plot_context_switches(agg, plots_dir)
    plot_throughput(agg, plots_dir)

    print("Generated 5 plots in plots/")


if __name__ == "__main__":
    main()
