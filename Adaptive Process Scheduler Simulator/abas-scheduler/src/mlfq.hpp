#pragma once

#include "scheduler_base.hpp"

#include <array>
#include <deque>

class MLFQScheduler : public SchedulerBase {
public:
    static constexpr int NUM_LEVELS = 3;
    static constexpr int QUANTA[NUM_LEVELS] = {4, 8, 16};
    static constexpr int BOOST_INTERVAL = 50;

    std::string name() const override { return "MLFQ"; }

    SchedulerMetrics run(std::vector<Process>& processes, int num_cores) override {
        init_for_simulation(processes);
        const int n = static_cast<int>(processes.size());
        if (n == 0 || num_cores <= 0) {
            return build_metrics(name(), processes, num_cores, 0, 0);
        }

        std::array<std::vector<std::deque<int>>, NUM_LEVELS> level_queues;
        for (int lvl = 0; lvl < NUM_LEVELS; ++lvl) {
            level_queues[lvl].resize(num_cores);
        }

        std::vector<int> running(num_cores, -1);
        std::vector<int> running_level(num_cores, 0);
        std::vector<int> quantum_left(num_cores, 0);
        std::vector<int> slice_used(num_cores, 0);
        int completed = 0;
        int time = 0;
        int total_context_switches = 0;
        int next_arrival = 0;
        int last_boost = 0;

        auto core_has_work = [&](int core) {
            for (int lvl = 0; lvl < NUM_LEVELS; ++lvl) {
                if (!level_queues[lvl][core].empty()) {
                    return true;
                }
            }
            return false;
        };

        auto dispatch = [&](int core, int pid, int lvl) {
            if (running[core] != pid) {
                if (running[core] != -1 || pid != -1) {
                    ++total_context_switches;
                    if (pid != -1) {
                        ++processes[pid].context_switches;
                    }
                }
            }
            running[core] = pid;
            running_level[core] = lvl;
            quantum_left[core] = (pid == -1) ? 0 : QUANTA[lvl];
            slice_used[core] = 0;
        };

        auto pick_from_core = [&](int core) -> std::pair<int, int> {
            for (int lvl = 0; lvl < NUM_LEVELS; ++lvl) {
                if (!level_queues[lvl][core].empty()) {
                    const int pid = level_queues[lvl][core].front();
                    level_queues[lvl][core].pop_front();
                    return {pid, lvl};
                }
            }
            return {-1, 0};
        };

        auto try_steal = [&](int thief_core, int& stolen_pid, int& stolen_lvl) {
            for (int lvl = 0; lvl < NUM_LEVELS; ++lvl) {
                for (int c = 0; c < num_cores; ++c) {
                    if (c == thief_core) {
                        continue;
                    }
                    if (level_queues[lvl][c].size() > 2) {
                        stolen_pid = level_queues[lvl][c].back();
                        level_queues[lvl][c].pop_back();
                        stolen_lvl = lvl;
                        return true;
                    }
                }
            }
            return false;
        };

        auto boost_all = [&]() {
            for (int lvl = 1; lvl < NUM_LEVELS; ++lvl) {
                for (int c = 0; c < num_cores; ++c) {
                    while (!level_queues[lvl][c].empty()) {
                        level_queues[0][c].push_back(level_queues[lvl][c].front());
                        level_queues[lvl][c].pop_front();
                    }
                }
            }
            for (int c = 0; c < num_cores; ++c) {
                if (running[c] != -1 && running_level[c] > 0) {
                    level_queues[0][c].push_back(running[c]);
                    dispatch(c, -1, 0);
                }
            }
        };

        while (completed < n) {
            if (time - last_boost >= BOOST_INTERVAL) {
                boost_all();
                last_boost = time;
            }

            while (next_arrival < n && processes[next_arrival].arrival_time <= time) {
                assign_to_shortest_queue(level_queues[0], next_arrival);
                ++next_arrival;
            }

            for (int c = 0; c < num_cores; ++c) {
                if (running[c] == -1) {
                    if (!core_has_work(c)) {
                        int stolen = -1;
                        int stolen_lvl = 0;
                        if (try_steal(c, stolen, stolen_lvl)) {
                            level_queues[stolen_lvl][c].push_back(stolen);
                        }
                    }
                    auto [pid, lvl] = pick_from_core(c);
                    if (pid != -1) {
                        dispatch(c, pid, lvl);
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
                    dispatch(c, -1, 0);
                } else if (quantum_left[c] <= 0) {
                    const int lvl = running_level[c];
                    const int pid = running[c];
                    if (slice_used[c] >= QUANTA[lvl] && lvl < NUM_LEVELS - 1) {
                        level_queues[lvl + 1][c].push_back(pid);
                    } else {
                        level_queues[lvl][c].push_back(pid);
                    }
                    dispatch(c, -1, 0);
                }
            }

            ++time;
        }

        return build_metrics(name(), processes, num_cores, time, total_context_switches);
    }
};
