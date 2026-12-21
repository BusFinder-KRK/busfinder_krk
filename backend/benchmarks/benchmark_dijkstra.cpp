#include <benchmark/benchmark.h>
#include <chrono>
#include "routing.h"
#include "config.h"

static void BenchMarkDijkstra(benchmark::State& state) {
    auto now_sec = floor<std::chrono::seconds>(std::chrono::system_clock::now());
    const std::chrono::zoned_time<std::chrono::seconds> time_arg{std::chrono::current_zone(), now_sec};
    Routing r(time_arg, Config::walking_csv_path, 30, 0.5,
               1.01, 60, 40);
    std::string biprostal = "7420";
    std::string friedleina = "13906";

    size_t out_nodes_visited =0;
    //can i alos make google benchmarks count the nodes or sth not jsut time?
    for (auto _ : state) {
        out_nodes_visited =0;
        auto result = r.find_route(biprostal, friedleina, time_arg, &out_nodes_visited);
        benchmark::DoNotOptimize(result);
    }
    state.counters["node_counter"] = static_cast<double>(out_nodes_visited);
}

BENCHMARK(BenchMarkDijkstra);
BENCHMARK_MAIN();