#include "benchmark/benchmark.h"
#include "iostream"
#include "binary_interval_trees/binary_interval_trees.hpp"

// BM_IntervalTrees_calculateCoverageSetWithIncreasingTreeSize benchmarks the change in compute time of the coverage set for
// the leaf node with value 0 as the tree size grows by increasing the number of significant bits. The interval tree height
// is equal to the number of significant bits. This function should scale at least linearly.
// template<int treeSize>
// static void BM_IntervalTrees_calculateCoverageSetWithIncreasingTreeSize(benchmark::State& state) {
//     for (auto _ : state) {
//         // state.counters["Set Size"] = res.size();
//         auto res = binary_interval_trees::calculateCoverageSetForValueNaive(1, treeSize);
//         benchmark::DoNotOptimize(res);
//     }
// }
// BENCHMARK(BM_IntervalTrees_calculateCoverageSetWithIncreasingTreeSize<2>);
// BENCHMARK(BM_IntervalTrees_calculateCoverageSetWithIncreasingTreeSize<4>);
// BENCHMARK(BM_IntervalTrees_calculateCoverageSetWithIncreasingTreeSize<8>);
// BENCHMARK(BM_IntervalTrees_calculateCoverageSetWithIncreasingTreeSize<16>);
// BENCHMARK(BM_IntervalTrees_calculateCoverageSetWithIncreasingTreeSize<32>);
// BENCHMARK(BM_IntervalTrees_calculateCoverageSetWithIncreasingTreeSize<64>);

static void BM_IntervalTrees_calculateCoverageSetWithIncreasingTreeSize(benchmark::State& state) {
    for (auto _ : state) {
        // state.counters["Set Size"] = res.size();
        auto res = binary_interval_trees::calculateCoverageSetForValueArray(1, state.range(0));
        benchmark::DoNotOptimize(res);
    }
    state.SetComplexityN(state.range(0));
}
BENCHMARK(BM_IntervalTrees_calculateCoverageSetWithIncreasingTreeSize)->RangeMultiplier(2)->Range(1, 64)->Complexity();

// BM_IntervalTrees_leafNodesAtEndOfPath benchmarks the compute time of leaf node calculation from a given node, with an
// increasing number of bits to add to the starting node.
template<int treeSize>
static void BM_IntervalTrees_leafNodesAtEndOfPath(benchmark::State& state) {
    for (auto _ : state) {
        auto res = binary_interval_trees::leafNodesAtEndOfPath(0ull, 64, treeSize);
        benchmark::DoNotOptimize(res);
    }
}
BENCHMARK(BM_IntervalTrees_leafNodesAtEndOfPath<2>);
BENCHMARK(BM_IntervalTrees_leafNodesAtEndOfPath<4>);
BENCHMARK(BM_IntervalTrees_leafNodesAtEndOfPath<8>);
BENCHMARK(BM_IntervalTrees_leafNodesAtEndOfPath<16>);
BENCHMARK(BM_IntervalTrees_leafNodesAtEndOfPath<32>);
BENCHMARK(BM_IntervalTrees_leafNodesAtEndOfPath<64>);

template<int treeSize>
static void BM_IntervalTrees_CalculateNodeID(benchmark::State& state) {
    for (auto _ : state) {
        benchmark::DoNotOptimize(binary_interval_trees::calculateNodeID(4, treeSize));
    }
}
BENCHMARK(BM_IntervalTrees_CalculateNodeID<2>);
BENCHMARK(BM_IntervalTrees_CalculateNodeID<4>);
BENCHMARK(BM_IntervalTrees_CalculateNodeID<8>);
BENCHMARK(BM_IntervalTrees_CalculateNodeID<16>);
BENCHMARK(BM_IntervalTrees_CalculateNodeID<32>);
BENCHMARK(BM_IntervalTrees_CalculateNodeID<64>);
