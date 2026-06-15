#pragma once

#include "scheduler_base.hpp"

#include <algorithm>
#include <deque>
#include <vector>

class ABASScheduler : public SchedulerBase {
public:
    std::string name() const override { return "ABAS"; }

    SchedulerMetrics run(std::vector<Process>& processes, int num_cores) override {
        init_for_simulation(processes);
        const int n = static_cast<int>(processes.size());
        if (n == 0 || num_cores <= 0) {
            return build_metrics(name(), processes, num_cores, 0, 0);
        }

        std::vector<std::deque<int>> queues(num_cores);
        std::vector<int> running(num_cores, -1);
        std::vector<int> quantum_left(num_cores, 0);
        std::vector<int> slice_used(num_cores, 0);
        int completed = 0;
        int time = 0;
        int total_context_switches = 0;
        int next_arrival = 0;

        auto dispatch = [&](int core, int pid, bool count_switch = true) {
            if (running[core] != pid) {
                if (count_switch && (running[core] != -1 || pid != -1)) {
                    ++total_context_switches;
                    if (pid != -1) {
                        ++processes[pid].context_switches;
                    }
                }
            }
            running[core] = pid;
            quantum_left[core] = (pid == -1) ? 0 : compute_adaptive_quantum(processes[pid]);
            slice_used[core] = 0;
        };

        auto pick_highest_abas = [&](const std::deque<int>& q) -> int {
            if (q.empty()) {
                return -1;
            }
            int best_idx = q.front();
            int best_q = compute_adaptive_quantum(processes[best_idx]);
            for (int pid : q) {
                const int aq = compute_adaptive_quantum(processes[pid]);
                if (aq < best_q || (aq == best_q && processes[pid].priority < processes[best_idx].priority)) {
                    best_q = aq;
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

        auto finish_slice = [&](int core, bool finished) {
            const int pid = running[core];
            if (pid == -1) {
                return;
            }
            const int used = slice_used[core];
            if (finished) {
                record_burst_slice(processes[pid], used);
                dispatch(core, -1, false);
            } else if (quantum_left[core] <= 0) {
                record_burst_slice(processes[pid], used);
                queues[core].push_back(pid);
                dispatch(core, -1);
            }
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
                    const int pick = pick_highest_abas(queues[c]);
                    if (pick != -1) {
                        remove_from_queue(queues[c], pick);
                        dispatch(c, pick);
                    }
                } else {
                    const int running_q = compute_adaptive_quantum(processes[running[c]]);
                    const int pick = pick_highest_abas(queues[c]);
                    if (pick != -1) {
                        const int pick_q = compute_adaptive_quantum(processes[pick]);
                        if (pick_q < running_q ||
                            (pick_q == running_q && processes[pick].priority < processes[running[c]].priority)) {
                            queues[c].push_back(running[c]);
                            remove_from_queue(queues[c], pick);
                            dispatch(c, pick);
                        }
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
                ++slice_used[c];

                if (p.remaining_time <= 0) {
                    p.completion_time = time + 1;
                    p.turnaround_time = p.completion_time - p.arrival_time;
                    p.waiting_time = p.turnaround_time - p.burst_time;
                    ++completed;
                    finish_slice(c, true);
                } else if (quantum_left[c] <= 0) {
                    finish_slice(c, false);
                }
            }

            ++time;
        }

        return build_metrics(name(), processes, num_cores, time, total_context_switches);
    }
};
