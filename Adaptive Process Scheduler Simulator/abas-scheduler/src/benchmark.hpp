#pragma once

#include "abas.hpp"
#include "fcfs.hpp"
#include "metrics.hpp"
#include "mlfq.hpp"
#include "priority.hpp"
#include "process.hpp"
#include "round_robin.hpp"
#include "scheduler_base.hpp"

#include <fstream>
#include <memory>
#include <string>
#include <vector>

struct BenchmarkConfig {
    int num_processes = 50;
    int num_cores = 4;
    std::string workload = "mixed";
    int repeats = 5;
    std::string output_file = "results/benchmark_results.csv";
    bool full_matrix = false;
};

struct BenchmarkRow {
    std::string scheduler;
    int num_processes;
    int num_cores;
    std::string workload;
    int repeat;
    double avg_turnaround;
    double avg_waiting;
    double cpu_utilization;
    int context_switches;
    double throughput;
};

std::vector<Process> generate_processes(int count, const std::string& workload, unsigned int seed);
std::vector<std::unique_ptr<SchedulerBase>> create_schedulers();
bool run_correctness_tests();
void print_summary_table(const std::vector<SchedulerMetrics>& results);
void run_single_benchmark(const BenchmarkConfig& config);
void run_full_matrix(const BenchmarkConfig& config);
void append_csv_row(std::ofstream& out, const BenchmarkRow& row, bool write_header);
