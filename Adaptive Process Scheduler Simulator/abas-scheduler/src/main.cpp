#include "benchmark.hpp"

#include <cstring>
#include <iostream>
#include <string>

namespace {

void print_usage() {
    std::cout << "Adaptive Burst-Aware Scheduler (ABAS) Benchmark\n\n";
    std::cout << "Usage:\n";
    std::cout << "  abas_benchmark [options]\n\n";
    std::cout << "Options:\n";
    std::cout << "  --processes N     Number of processes (default: 50)\n";
    std::cout << "  --cores N         Simulated CPU cores (default: 4)\n";
    std::cout << "  --workload TYPE   cpu | io | mixed (default: mixed)\n";
    std::cout << "  --repeats N       Repeats per configuration (default: 5)\n";
    std::cout << "  --output FILE     CSV output path (default: results/benchmark_results.csv)\n";
    std::cout << "  --test            Run correctness checks and exit\n";
    std::cout << "  --help            Show this help message\n\n";
    std::cout << "With no arguments, runs the full benchmark matrix.\n";
}

BenchmarkConfig parse_args(int argc, char* argv[]) {
    BenchmarkConfig config{};
    bool any_config_arg = false;

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--help" || arg == "-h") {
            print_usage();
            std::exit(0);
        } else if (arg == "--test") {
            const bool ok = run_correctness_tests();
            std::exit(ok ? 0 : 1);
        } else if (arg == "--full-matrix") {
            config.full_matrix = true;
        } else if (arg == "--processes" && i + 1 < argc) {
            config.num_processes = std::stoi(argv[++i]);
            any_config_arg = true;
        } else if (arg == "--cores" && i + 1 < argc) {
            config.num_cores = std::stoi(argv[++i]);
            any_config_arg = true;
        } else if (arg == "--workload" && i + 1 < argc) {
            config.workload = argv[++i];
            any_config_arg = true;
        } else if (arg == "--repeats" && i + 1 < argc) {
            config.repeats = std::stoi(argv[++i]);
            any_config_arg = true;
        } else if (arg == "--output" && i + 1 < argc) {
            config.output_file = argv[++i];
        } else {
            std::cerr << "Unknown argument: " << arg << '\n';
            print_usage();
            std::exit(1);
        }
    }

    if (!any_config_arg) {
        config.full_matrix = true;
    }
    return config;
}

}  // namespace

int main(int argc, char* argv[]) {
    std::cout << "=== Adaptive Burst-Aware Scheduler (ABAS) ===\n";

    const BenchmarkConfig config = parse_args(argc, argv);

    if (!run_correctness_tests()) {
        std::cerr << "Correctness tests failed. Aborting benchmark.\n";
        return 1;
    }

    if (config.full_matrix) {
        std::cout << "Running full benchmark matrix...\n";
        run_full_matrix(config);
    } else {
        std::cout << "Running single configuration: processes=" << config.num_processes
                  << ", cores=" << config.num_cores << ", workload=" << config.workload
                  << ", repeats=" << config.repeats << '\n';
        run_single_benchmark(config);
    }

    return 0;
}
