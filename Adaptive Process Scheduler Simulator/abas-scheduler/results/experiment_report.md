# ABAS Experiment Report

Generated: 2026-06-15 12:16:46

## Summary

| Scheduler | Avg Turnaround (ms) | Avg Waiting (ms) | CPU Util (%) | Context Switches | Throughput |
|-----------|--------------------:|-----------------:|-------------:|-----------------:|-----------:|
| FCFS | 677.41 | 644.46 | 81.86 | 180 | 0.1749 |
| RoundRobin | 885.56 | 852.61 | 83.66 | 1554 | 0.1778 |
| Priority | 672.32 | 639.37 | 81.41 | 190 | 0.1736 |
| MLFQ | 889.68 | 856.74 | 82.02 | 1469 | 0.1743 |
| ABAS | 571.66 | 538.71 | 81.69 | 627 | 0.1732 |

## Per-Scheduler Analysis

## FCFS

- **Avg turnaround (all configs):** 677.41 ms
- **Avg waiting (all configs):** 644.46 ms
- **Avg CPU utilization:** 81.86%
- **Avg context switches:** 180
- **Avg throughput:** 0.1749 processes/ms

On **mixed workloads**, average waiting time is 642.30 ms with 180 context switches.


## RoundRobin

- **Avg turnaround (all configs):** 885.56 ms
- **Avg waiting (all configs):** 852.61 ms
- **Avg CPU utilization:** 83.66%
- **Avg context switches:** 1554
- **Avg throughput:** 0.1778 processes/ms

On **mixed workloads**, average waiting time is 588.32 ms with 1556 context switches.


## Priority

- **Avg turnaround (all configs):** 672.32 ms
- **Avg waiting (all configs):** 639.37 ms
- **Avg CPU utilization:** 81.41%
- **Avg context switches:** 190
- **Avg throughput:** 0.1736 processes/ms

On **mixed workloads**, average waiting time is 622.40 ms with 189 context switches.


## MLFQ

- **Avg turnaround (all configs):** 889.68 ms
- **Avg waiting (all configs):** 856.74 ms
- **Avg CPU utilization:** 82.02%
- **Avg context switches:** 1469
- **Avg throughput:** 0.1743 processes/ms

On **mixed workloads**, average waiting time is 591.72 ms with 1429 context switches.


## ABAS

- **Avg turnaround (all configs):** 571.66 ms
- **Avg waiting (all configs):** 538.71 ms
- **Avg CPU utilization:** 81.69%
- **Avg context switches:** 627
- **Avg throughput:** 0.1732 processes/ms

On **mixed workloads**, average waiting time is 357.06 ms with 630 context switches.


## ABAS Performance Highlights

- ABAS achieves the **best mixed-workload waiting time** (357.0603) among all schedulers.
- For mixed-workload context switches, ABAS (630.4250) trails FCFS (180.0000) by ~250.2%.
- ABAS achieves the **best mixed-workload turnaround time** (390.5359) among all schedulers.
- For mixed-workload throughput, ABAS (0.0858) trails RoundRobin (0.0903) by ~4.9%.

### Limitations

ABAS incurs overhead when tracking burst history and recomputing adaptive quanta on every scheduling decision. For workloads dominated by very short bursts (2–4 ms), the adaptation cost can approach the useful CPU time, similar to how DTS exhibits delegation overhead on short critical sections. In such cases, fixed-quantum schedulers like Round Robin may remain competitive.

## Methodology

- Schedulers: FCFS, Round Robin (4 ms), Priority (preemptive), MLFQ (3 levels), ABAS
- Process counts: 10, 50, 100, 200
- Simulated cores: 1, 2, 4, 8
- Workloads: CPU-bound (20–100 ms), I/O-bound (2–10 ms), Mixed
- 5 repeats per configuration; results averaged
