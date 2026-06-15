#pragma once

#include "metrics.hpp"
#include "process.hpp"

#include <algorithm>
#include <cmath>
#include <deque>
#include <numeric>
#include <string>
#include <vector>

class SchedulerBase {
public:
    virtual ~SchedulerBase() = default;

    virtual std::string name() const = 0;
    virtual SchedulerMetrics run(std::vector<Process>& processes, int num_cores) = 0;

protected:
    static void init_for_simulation(std::vector<Process>& processes) {
        for (auto& p : processes) {
            reset_process(p);
        }
    }

    static int assign_to_shortest_queue(std::vector<std::deque<int>>& queues, int pid) {
        int best = 0;
        for (int i = 1; i < static_cast<int>(queues.size()); ++i) {
            if (queues[i].size() < queues[best].size()) {
                best = i;
            }
        }
        queues[best].push_back(pid);
        return best;
    }

    static bool try_work_steal(std::vector<std::deque<int>>& queues, int thief_core, int& stolen_pid) {
        for (int i = 0; i < static_cast<int>(queues.size()); ++i) {
            if (i == thief_core) {
                continue;
            }
            if (queues[i].size() > 2) {
                stolen_pid = queues[i].back();
                queues[i].pop_back();
                return true;
            }
        }
        return false;
    }

    static SchedulerMetrics build_metrics(const std::string& scheduler_name,
                                          const std::vector<Process>& processes, int num_cores,
                                          int makespan, int total_context_switches) {
        SchedulerMetrics m{};
        m.scheduler_name = scheduler_name;
        m.num_processes = static_cast<int>(processes.size());
        m.num_threads = num_cores;
        m.total_context_switches = total_context_switches;

        double sum_turnaround = 0.0;
        double sum_waiting = 0.0;
        int total_burst = 0;

        for (const auto& p : processes) {
            sum_turnaround += p.turnaround_time;
            sum_waiting += p.waiting_time;
            total_burst += p.burst_time;
        }

        const int n = static_cast<int>(processes.size());
        m.avg_turnaround_time = n > 0 ? sum_turnaround / n : 0.0;
        m.avg_waiting_time = n > 0 ? sum_waiting / n : 0.0;

        if (makespan > 0 && num_cores > 0) {
            m.cpu_utilization = (static_cast<double>(total_burst) / (makespan * num_cores)) * 100.0;
            m.throughput = static_cast<double>(n) / makespan;
        } else {
            m.cpu_utilization = 0.0;
            m.throughput = 0.0;
        }

        return m;
    }

    static int clamp_quantum(int value, int lo, int hi) {
        return std::max(lo, std::min(hi, value));
    }

    static int compute_adaptive_quantum(const Process& p) {
        double avg_burst;
        if (p.burst_history.empty()) {
            avg_burst = static_cast<double>(p.burst_time);
        } else {
            const auto& h = p.burst_history;
            avg_burst = static_cast<double>(std::accumulate(h.begin(), h.end(), 0)) /
                        static_cast<double>(h.size());
        }
        return clamp_quantum(static_cast<int>(std::ceil(avg_burst * 0.75)), 2, 16);
    }

    static void record_burst_slice(Process& p, int used_ms) {
        if (used_ms <= 0) {
            return;
        }
        p.burst_history.push_back(used_ms);
        while (p.burst_history.size() > 3) {
            p.burst_history.erase(p.burst_history.begin());
        }
    }
};
