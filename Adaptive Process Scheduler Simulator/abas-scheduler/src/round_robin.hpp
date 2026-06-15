#pragma once

#include "scheduler_base.hpp"

#include <deque>

class RoundRobinScheduler : public SchedulerBase {
public:
    static constexpr int QUANTUM = 4;

    std::string name() const override { return "RoundRobin"; }

    SchedulerMetrics run(std::vector<Process>& processes, int num_cores) override {
        init_for_simulation(processes);
        const int n = static_cast<int>(processes.size());
        if (n == 0 || num_cores <= 0) {
            return build_metrics(name(), processes, num_cores, 0, 0);
        }

        std::vector<std::deque<int>> queues(num_cores);
        std::vector<int> running(num_cores, -1);
        std::vector<int> quantum_left(num_cores, 0);
        int completed = 0;
        int time = 0;
        int total_context_switches = 0;
        int next_arrival = 0;

        auto dispatch = [&](int core, int pid) {
            if (running[core] != pid) {
                if (running[core] != -1 || pid != -1) {
                    ++total_context_switches;
                    if (pid != -1) {
                        ++processes[pid].context_switches;
                    }
                }
            }
            running[core] = pid;
            quantum_left[core] = (pid == -1) ? 0 : QUANTUM;
        };

        auto preempt_to_queue = [&](int core) {
            const int pid = running[core];
            if (pid != -1) {
                queues[core].push_back(pid);
            }
            dispatch(core, -1);
        };

        while (completed < n) {
            while (next_arrival < n && processes[next_arrival].arrival_time <= time) {
                assign_to_shortest_queue(queues, next_arrival);
                ++next_arrival;
            }

            for (int c = 0; c < num_cores; ++c) {
                if (running[c] == -1) {
                    int stolen = -1;
                    if (queues[c].empty() && try_work_steal(queues, c, stolen)) {
                        queues[c].push_back(stolen);
                    }
                    if (!queues[c].empty()) {
                        dispatch(c, queues[c].front());
                        queues[c].pop_front();
                    }
                }
            }

            for (int c = 0; c < num_cores; ++c) {
                if (running[c] == -1) {
                    continue;
                }
                auto& p = processes[running[c]];
                --p.remaining_time;
                --quantum_left[c];

                if (p.remaining_time <= 0) {
                    p.completion_time = time + 1;
                    p.turnaround_time = p.completion_time - p.arrival_time;
                    p.waiting_time = p.turnaround_time - p.burst_time;
                    ++completed;
                    dispatch(c, -1);
                } else if (quantum_left[c] <= 0) {
                    queues[c].push_back(running[c]);
                    dispatch(c, -1);
                }
            }

            ++time;
        }

        return build_metrics(name(), processes, num_cores, time, total_context_switches);
    }
};
