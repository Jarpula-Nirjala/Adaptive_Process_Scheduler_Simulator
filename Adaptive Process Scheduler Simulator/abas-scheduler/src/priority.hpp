#pragma once

#include "scheduler_base.hpp"

#include <deque>
#include <limits>

class PriorityScheduler : public SchedulerBase {
public:
    std::string name() const override { return "Priority"; }

    SchedulerMetrics run(std::vector<Process>& processes, int num_cores) override {
        init_for_simulation(processes);
        const int n = static_cast<int>(processes.size());
        if (n == 0 || num_cores <= 0) {
            return build_metrics(name(), processes, num_cores, 0, 0);
        }

        std::vector<std::deque<int>> queues(num_cores);
        std::vector<int> running(num_cores, -1);
        int completed = 0;
        int time = 0;
        int total_context_switches = 0;
        int next_arrival = 0;

        auto pick_highest = [&](const std::deque<int>& q) -> int {
            if (q.empty()) {
                return -1;
            }
            int best_idx = q.front();
            int best_pri = processes[best_idx].priority;
            for (int pid : q) {
                if (processes[pid].priority < best_pri) {
                    best_pri = processes[pid].priority;
                    best_idx = pid;
                }
            }
            return best_idx;
        };

        auto remove_from_queue = [&](std::deque<int>& q, int pid) {
            for (auto it = q.begin(); it != q.end(); ++it) {
                if (*it == pid) {
                    q.erase(it);
                    return;
                }
            }
        };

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
                    const int pick = pick_highest(queues[c]);
                    if (pick != -1) {
                        remove_from_queue(queues[c], pick);
                        dispatch(c, pick);
                    }
                } else {
                    const int running_pri = processes[running[c]].priority;
                    const int pick = pick_highest(queues[c]);
                    if (pick != -1 && processes[pick].priority < running_pri) {
                        queues[c].push_back(running[c]);
                        remove_from_queue(queues[c], pick);
                        dispatch(c, pick);
                    }
                }
            }

            for (int c = 0; c < num_cores; ++c) {
                if (running[c] == -1) {
                    continue;
                }
                auto& p = processes[running[c]];
                --p.remaining_time;
                if (p.remaining_time <= 0) {
                    p.completion_time = time + 1;
                    p.turnaround_time = p.completion_time - p.arrival_time;
                    p.waiting_time = p.turnaround_time - p.burst_time;
                    ++completed;
                    dispatch(c, -1);
                }
            }

            ++time;
        }

        return build_metrics(name(), processes, num_cores, time, total_context_switches);
    }
};
