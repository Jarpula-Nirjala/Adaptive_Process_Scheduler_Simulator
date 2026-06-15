#include "benchmark.hpp"

#include <algorithm>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <random>
#include <sstream>

namespace {

int random_burst(std::mt19937& rng, const std::string& workload) {
    if (workload == "cpu") {
        std::uniform_int_distribution<int> dist(20, 100);
        return dist(rng);
    }
    if (workload == "io") {
        std::uniform_int_distribution<int> dist(2, 10);
        return dist(rng);
    }
    std::uniform_int_distribution<int> coin(0, 1);
    if (coin(rng) == 0) {
        std::uniform_int_distribution<int> dist(20, 100);
        return dist(rng);
    }
    std::uniform_int_distribution<int> dist(2, 10);
    return dist(rng);
}

}  // namespace

std::vector<Process> generate_processes(int count, const std::string& workload, unsigned int seed) {
    std::mt19937 rng(seed);
    std::uniform_int_distribution<int> arrival_dist(0, 100);
    std::uniform_int_distribution<int> priority_dist(1, 10);

    std::vector<Process> processes;
    processes.reserve(count);
    for (int i = 0; i < count; ++i) {
        Process p{};
        p.pid = i;
        p.arrival_time = arrival_dist(rng);
        p.burst_time = random_burst(rng, workload);
        p.remaining_time = p.burst_time;
        p.priority = priority_dist(rng);
        p.completion_time = -1;
        p.turnaround_time = 0;
        p.waiting_time = 0;
        p.context_switches = 0;
        processes.push_back(p);
    }

    std::sort(processes.begin(), processes.end(),
              [](const Process& a, const Process& b) { return a.arrival_time < b.arrival_time; });
    return processes;
}

std::vector<std::unique_ptr<SchedulerBase>> create_schedulers() {
    std::vector<std::unique_ptr<SchedulerBase>> schedulers;
    schedulers.push_back(std::make_unique<FCFSScheduler>());
    schedulers.push_back(std::make_unique<RoundRobinScheduler>());
    schedulers.push_back(std::make_unique<PriorityScheduler>());
    schedulers.push_back(std::make_unique<MLFQScheduler>());
    schedulers.push_back(std::make_unique<ABASScheduler>());
    return schedulers;
}

bool run_correctness_tests() {
    auto schedulers = create_schedulers();
    const std::vector<std::string> workloads = {"cpu", "io", "mixed"};
    const std::vector<int> core_counts = {1, 2, 4};
    bool all_passed = true;

    for (const auto& workload : workloads) {
        for (int cores : core_counts) {
            auto processes = generate_processes(20, workload, 42);
            for (const auto& scheduler : schedulers) {
                auto copy = processes;
                const auto metrics = scheduler->run(copy, cores);

                for (const auto& p : copy) {
                    if (p.completion_time < 0) {
                        std::cerr << "[FAIL] " << scheduler->name() << ": process " << p.pid
                                  << " did not complete\n";
                        all_passed = false;
                    }
                    if (p.waiting_time < 0) {
                        std::cerr << "[FAIL] " << scheduler->name() << ": negative waiting for pid "
                                  << p.pid << "\n";
                        all_passed = false;
                    }
                    if (p.turnaround_time < p.burst_time) {
                        std::cerr << "[FAIL] " << scheduler->name()
                                  << ": turnaround < burst for pid " << p.pid << "\n";
                        all_passed = false;
                    }
                }

                if (metrics.num_processes != static_cast<int>(copy.size())) {
                    std::cerr << "[FAIL] " << scheduler->name() << ": process count mismatch\n";
                    all_passed = false;
                }
            }
        }
    }

    if (all_passed) {
        std::cout << "All correctness tests passed.\n";
    }
    return all_passed;
}

void print_summary_table(const std::vector<SchedulerMetrics>& results) {
    std::cout << std::left << std::setw(12) << "Scheduler" << std::setw(10) << "Turnaround"
              << std::setw(10) << "Waiting" << std::setw(12) << "CPU%" << std::setw(10)
              << "CtxSw" << std::setw(12) << "Throughput" << '\n';
    std::cout << std::string(66, '-') << '\n';
    for (const auto& m : results) {
        std::cout << std::left << std::setw(12) << m.scheduler_name << std::fixed
                  << std::setprecision(2) << std::setw(10) << m.avg_turnaround_time << std::setw(10)
                  << m.avg_waiting_time << std::setw(12) << m.cpu_utilization << std::setw(10)
                  << m.total_context_switches << std::setprecision(4) << std::setw(12)
                  << m.throughput << '\n';
    }
    std::cout << '\n';
}

void append_csv_row(std::ofstream& out, const BenchmarkRow& row, bool write_header) {
    if (write_header) {
        out << "scheduler,num_processes,num_cores,workload,repeat,avg_turnaround,avg_waiting,"
               "cpu_utilization,context_switches,throughput\n";
    }
    out << row.scheduler << ',' << row.num_processes << ',' << row.num_cores << ',' << row.workload
        << ',' << row.repeat << ',' << std::fixed << std::setprecision(4) << row.avg_turnaround
        << ',' << row.avg_waiting << ',' << row.cpu_utilization << ',' << row.context_switches
        << ',' << row.throughput << '\n';
}

void run_single_benchmark(const BenchmarkConfig& config) {
    auto schedulers = create_schedulers();
    std::vector<SchedulerMetrics> summary;

    for (int repeat = 0; repeat < config.repeats; ++repeat) {
        const unsigned int seed = 1000 + static_cast<unsigned int>(repeat);
        auto processes = generate_processes(config.num_processes, config.workload, seed);

        for (const auto& scheduler : schedulers) {
            auto copy = processes;
            const auto metrics = scheduler->run(copy, config.num_cores);
            summary.push_back(metrics);
        }
    }

    std::vector<SchedulerMetrics> averaged;
    for (const auto& scheduler : schedulers) {
        const std::string& name = scheduler->name();
        double sum_ta = 0, sum_wt = 0, sum_cpu = 0, sum_tp = 0;
        int sum_ctx = 0;
        int count = 0;
        for (const auto& m : summary) {
            if (m.scheduler_name == name) {
                sum_ta += m.avg_turnaround_time;
                sum_wt += m.avg_waiting_time;
                sum_cpu += m.cpu_utilization;
                sum_ctx += m.total_context_switches;
                sum_tp += m.throughput;
                ++count;
            }
        }
        if (count > 0) {
            SchedulerMetrics avg{};
            avg.scheduler_name = name;
            avg.avg_turnaround_time = sum_ta / count;
            avg.avg_waiting_time = sum_wt / count;
            avg.cpu_utilization = sum_cpu / count;
            avg.total_context_switches = sum_ctx / count;
            avg.throughput = sum_tp / count;
            avg.num_processes = config.num_processes;
            avg.num_threads = config.num_cores;
            averaged.push_back(avg);
        }
    }

    print_summary_table(averaged);
}

void run_full_matrix(const BenchmarkConfig& config) {
    const std::vector<int> process_counts = {10, 50, 100, 200};
    const std::vector<int> core_counts = {1, 2, 4, 8};
    const std::vector<std::string> workloads = {"cpu", "io", "mixed"};
    auto schedulers = create_schedulers();

    std::ofstream out(config.output_file, std::ios::trunc);
    if (!out) {
        std::cerr << "Failed to open output file: " << config.output_file << '\n';
        std::exit(1);
    }

    bool header_written = false;
    int total_runs = static_cast<int>(process_counts.size() * core_counts.size() * workloads.size() *
                                      config.repeats * schedulers.size());
    int run_idx = 0;

    for (int num_proc : process_counts) {
        for (int num_cores : core_counts) {
            for (const auto& workload : workloads) {
                for (int repeat = 0; repeat < config.repeats; ++repeat) {
                    const unsigned int seed =
                        static_cast<unsigned int>(num_proc * 10000 + num_cores * 1000 +
                                                  repeat * 10 + (workload == "cpu"   ? 1
                                                                : workload == "io" ? 2
                                                                                   : 3));
                    auto processes = generate_processes(num_proc, workload, seed);

                    for (const auto& scheduler : schedulers) {
                        auto copy = processes;
                        const auto metrics = scheduler->run(copy, num_cores);

                        BenchmarkRow row{};
                        row.scheduler = metrics.scheduler_name;
                        row.num_processes = num_proc;
                        row.num_cores = num_cores;
                        row.workload = workload;
                        row.repeat = repeat;
                        row.avg_turnaround = metrics.avg_turnaround_time;
                        row.avg_waiting = metrics.avg_waiting_time;
                        row.cpu_utilization = metrics.cpu_utilization;
                        row.context_switches = metrics.total_context_switches;
                        row.throughput = metrics.throughput;

                        append_csv_row(out, row, !header_written);
                        header_written = true;

                        ++run_idx;
                        if (run_idx % 50 == 0 || run_idx == total_runs) {
                            std::cout << "Progress: " << run_idx << "/" << total_runs << " runs\n";
                        }
                    }
                }
            }
        }
    }

    out.close();
    std::cout << "Results written to " << config.output_file << '\n';
}
