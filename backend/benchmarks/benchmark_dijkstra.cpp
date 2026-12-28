#include <benchmark/benchmark.h>
#include <chrono>
#include "routing.h"
#include "config.h"

struct TestRoute {
    std::string name;
    std::string start;
    std::string target;
};

static const std::vector<TestRoute> vecOfRoutes = {
    {"Biprostal -> Friedlein", "7420", "13906"},
    {"Bronowice SKA -> Filharmonia","13531", "7813"},
    {"Prądnik Biały Zachód -> Zielińskiego", "17715", "8098"},
    {"UKEN -> Kuklińskiego", "17765", "8123"},
    {"Borek Fałęcki -> Rondo Grunwaldzkie", "9722", "13180"}
};

static const std::chrono::zoned_time<std::chrono::seconds> fixedTime{
    std::chrono::current_zone(),
    std::chrono::sys_days{std::chrono::year{2026} / 12 / 28} + std::chrono::hours{8}
};

static void BenchMarkDijkstra(benchmark::State& state) {
    Routing r(fixedTime, Config::walking_csv_path, {30, 0.5, 1.01, 60, 40});
    const auto& route = vecOfRoutes[state.range(0)];
    state.SetLabel(route.name);

    size_t out_nodes_visited =0;
    for (auto _ : state) {
        out_nodes_visited =0;
        auto result = r.find_route(route.start, route.target, fixedTime, &out_nodes_visited);
        benchmark::DoNotOptimize(result);
    }
    state.counters["node_counter"] = static_cast<double>(out_nodes_visited);
}

BENCHMARK(BenchMarkDijkstra)
    ->DenseRange(0, 4)
    ->Unit(benchmark::kMillisecond)
            ->ComputeStatistics("mean", [](const std::vector<double>& v) {
                double sum = 0;
                for (const double x : v) sum += x;
                return sum / v.size();
            });
BENCHMARK_MAIN();
