# Adaptive Burst-Aware Scheduler (ABAS)

A discrete-event CPU scheduling simulator and benchmark suite for multiprocessor server environments.

## Overview

This project implements and compares five scheduling algorithms—four classical policies plus **ABAS**, a novel adaptive scheduler that sizes per-process time quanta from recent burst history to balance throughput and responsiveness.

**Schedulers included:**

| Algorithm | Description |
|-----------|-------------|
| **FCFS** | First Come First Serve (non-preemptive) |
| **Round Robin** | Fixed 4 ms quantum |
| **Priority** | Preemptive priority scheduling (lower number = higher priority) |
| **MLFQ** | 3-level Multi-Level Feedback Queue (4 / 8 / 16 ms quanta) |
| **ABAS** | Adaptive Burst-Aware Scheduling (dynamic 2–16 ms quanta) |

## Project Layout

```
abas-scheduler/
├── src/
│   ├── process.hpp          # Process struct and state enum
│   ├── scheduler_base.hpp   # Abstract base class and shared utilities
│   ├── fcfs.hpp             # FCFS scheduler
│   ├── round_robin.hpp      # Round Robin scheduler
│   ├── priority.hpp         # Priority preemptive scheduler
│   ├── mlfq.hpp             # MLFQ scheduler
│   ├── abas.hpp             # Adaptive Burst-Aware Scheduler
│   ├── metrics.hpp          # Benchmark metrics struct
│   ├── benchmark.hpp        # Benchmark runner interface
│   ├── benchmark.cpp        # Benchmark implementation
│   └── main.cpp             # Entry point
├── results/
│   ├── benchmark_results.csv
│   └── experiment_report.md
├── plots/
│   ├── turnaround_time.png
│   ├── waiting_time.png
│   ├── cpu_utilization.png
│   ├── context_switches.png
│   └── throughput.png
├── CMakeLists.txt
├── run_experiments.py       # Build, run, plot, report
├── plot_results.py
├── generate_report.py
├── README.md
├── .gitignore
└── LICENSE
```

## Requirements

- **CMake** 3.16 or newer
- **C++20** compiler (GCC 10+, Clang 12+, or MSVC 2019+)
- **Python** 3.10+
- Python packages: `pandas`, `matplotlib`, `seaborn`

```bash
pip install pandas matplotlib seaborn
```

## Quick Start

From the project root:

```bash
python run_experiments.py
```

This will:

1. Configure and build the C++ benchmark in `build/`
2. Run the full benchmark matrix
3. Write `results/benchmark_results.csv`
4. Generate all plots in `plots/`
5. Generate `results/experiment_report.md`

## Manual Build

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

**Windows:** `build/Release/abas_benchmark.exe`  
**Linux/macOS:** `build/abas_benchmark`

### Command-Line Options

```bash
# Full benchmark matrix (default when no args)
./build/abas_benchmark

# Single configuration
./build/abas_benchmark --processes 100 --cores 4 --workload mixed --repeats 5

# Correctness tests only
./build/abas_benchmark --test
```

| Flag | Default | Description |
|------|---------|-------------|
| `--processes N` | 50 | Number of processes |
| `--cores N` | 4 | Simulated CPU cores |
| `--workload TYPE` | mixed | `cpu`, `io`, or `mixed` |
| `--repeats N` | 5 | Repeats per configuration |
| `--output FILE` | `results/benchmark_results.csv` | CSV output path |
| `--test` | — | Run correctness checks |

## Benchmark Matrix

| Dimension | Values |
|-----------|--------|
| Schedulers | FCFS, RoundRobin, Priority, MLFQ, ABAS |
| Process counts | 10, 50, 100, 200 |
| CPU cores | 1, 2, 4, 8 |
| Workloads | CPU-bound (20–100 ms), I/O-bound (2–10 ms), Mixed |
| Repeats | 5 per configuration |

Processes are generated with:

- `arrival_time`: uniform random 0–100 ms
- `burst_time`: based on workload type
- `priority`: random 1–10

## Reading The Results

**CSV columns:** `scheduler`, `num_processes`, `num_cores`, `workload`, `repeat`, `avg_turnaround`, `avg_waiting`, `cpu_utilization`, `context_switches`, `throughput`

**Plots** (in `plots/`):

- `turnaround_time.png` — grouped bar chart by process count
- `waiting_time.png` — grouped bar chart by process count
- `cpu_utilization.png` — line chart across process counts
- `context_switches.png` — bar chart per scheduler
- `throughput.png` — line chart across process counts

**Report:** `results/experiment_report.md` contains summary tables, per-scheduler analysis, and ABAS highlights.

## ABAS Implementation Notes

ABAS is a **preemptive** scheduler that adapts each process's time quantum from its recent CPU behavior:

```
adaptive_quantum = clamp(ceil(moving_avg_burst × 0.75), 2, 16)
```

- `moving_avg_burst` = mean of the last 3 entries in `burst_history` (or `burst_time` if history is empty)
- After each time slice, the used burst is appended to `burst_history` (max 3 entries)
- Ready queue is ordered by adaptive quantum (shorter quantum → higher priority)
- Context switches are **not** penalized when a process finishes before its quantum expires

**Multi-core model:** Each core maintains an independent ready queue with **work-stealing**—if a core is idle and another has more than 2 waiting processes, one is stolen.

Simulation uses **discrete 1 ms time steps** (not wall-clock time).

## License

## License

This project is licensed under the MIT License.

Copyright (c) 2026 Jarpula Nirjala

See the [LICENSE](LICENSE) file for details..
