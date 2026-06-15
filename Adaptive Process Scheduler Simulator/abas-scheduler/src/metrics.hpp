#pragma once

#include <string>

struct SchedulerMetrics {
    std::string scheduler_name;
    double avg_turnaround_time;
    double avg_waiting_time;
    double cpu_utilization;
    int total_context_switches;
    double throughput;
    int num_processes;
    int num_threads;
};
