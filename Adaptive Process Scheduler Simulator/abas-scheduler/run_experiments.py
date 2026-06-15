#!/usr/bin/env python3
"""Build, run benchmarks, and generate plots/reports for ABAS."""

import os
import platform
import subprocess
import sys


def run_cmd(cmd, cwd=None):
    print(f"  > {' '.join(cmd)}")
    result = subprocess.run(cmd, cwd=cwd, check=False)
    if result.returncode != 0:
        print(f"Command failed with exit code {result.returncode}")
        sys.exit(result.returncode)


def find_binary(build_dir):
    if platform.system() == "Windows":
        candidates = [
            os.path.join(build_dir, "Release", "abas_benchmark.exe"),
            os.path.join(build_dir, "Debug", "abas_benchmark.exe"),
            os.path.join(build_dir, "abas_benchmark.exe"),
        ]
    else:
        candidates = [os.path.join(build_dir, "abas_benchmark")]
    for path in candidates:
        if os.path.isfile(path):
            return path
    return None


def main():
    root = os.path.dirname(os.path.abspath(__file__))
    build_dir = os.path.join(root, "build")
    results_dir = os.path.join(root, "results")
    plots_dir = os.path.join(root, "plots")

    print("=== ABAS Experiment Runner ===\n")

    print("[1/6] Creating directories...")
    os.makedirs(build_dir, exist_ok=True)
    os.makedirs(results_dir, exist_ok=True)
    os.makedirs(plots_dir, exist_ok=True)

    print("\n[2/6] Configuring CMake (Release)...")
    run_cmd(
        ["cmake", "-S", ".", "-B", "build", "-DCMAKE_BUILD_TYPE=Release"],
        cwd=root,
    )

    print("\n[3/6] Building abas_benchmark...")
    if platform.system() == "Windows":
        run_cmd(["cmake", "--build", "build", "--config", "Release"], cwd=root)
    else:
        run_cmd(["cmake", "--build", "build", "--config", "Release"], cwd=root)

    binary = find_binary(build_dir)
    if binary is None:
        print("ERROR: Could not find abas_benchmark binary in build/")
        sys.exit(1)
    print(f"  Found binary: {binary}")

    print("\n[4/6] Running full benchmark matrix...")
    csv_path = os.path.join(results_dir, "benchmark_results.csv")
    run_cmd([binary, "--full-matrix", "--output", csv_path], cwd=root)

    print("\n[5/6] Generating plots...")
    run_cmd([sys.executable, "plot_results.py"], cwd=root)

    print("\n[6/6] Generating experiment report...")
    run_cmd([sys.executable, "generate_report.py"], cwd=root)

    print("\n=== Done ===")
    print(f"  CSV:    {csv_path}")
    print(f"  Report: {os.path.join(results_dir, 'experiment_report.md')}")
    print(f"  Plots:  {plots_dir}/")


if __name__ == "__main__":
    main()
