#pragma once

#include <vector>

enum class ProcessState { READY, RUNNING, WAITING, TERMINATED };

struct Process {
    int pid;
    int arrival_time;
    int burst_time;
    int remaining_time;
    int priority;
    int completion_time;
    int turnaround_time;
    int waiting_time;
    int context_switches;
    std::vector<int> burst_history;
};

inline void reset_process(Process& p) {
    p.remaining_time = p.burst_time;
    p.completion_time = -1;
    p.turnaround_time = 0;
    p.waiting_time = 0;
    p.context_switches = 0;
    p.burst_history.clear();
}
