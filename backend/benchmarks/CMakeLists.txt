include(FetchContent)

set(BENCHMARK_ENABLE_TESTING OFF CACHE BOOL "" FORCE)
set(BENCHMARK_ENABLE_INSTALL OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
        googlebenchmark
        GIT_REPOSITORY https://github.com/google/benchmark.git
        GIT_TAG main
)
FetchContent_MakeAvailable(googlebenchmark)

add_executable(busfinder_benchmarks
        benchmark_dijkstra.cpp
)

target_link_libraries(busfinder_benchmarks PRIVATE
        busfinder_core_lib
        benchmark::benchmark
)