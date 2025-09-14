#include "benchmark/benchmark.h"
#include "random"

#include "binary_interval_trees/binary_interval_trees.hpp"
#include "private/seeding/range_generator_seeds.hpp"
#include "private/range_generator.h"
#include "private/global_counter.hpp"

using MCSAlgorithm = std::vector<__uint128_t>(*)(binary_interval_trees::range<uint64_t> r, int8_t sBits);

// Calculate 100 random ranges for 100 random seeds and calculate their MCSs
template<MCSAlgorithm A, uint64_t treeSize>
static void BM_IntervalTrees_MCSRandomRanges(benchmark::State& state) {
    uint64_t max = (1ull << treeSize) - 1;
    if (treeSize == 64) max = LLONG_MAX - 1;

    std::vector<binary_interval_trees::range<uint64_t>> benchRanges;
    for (const auto seed : seeds::range_gen_seeds) {
        range_generator::RangeGenerator<uint64_t> rg(0, max, &seed);
        rg.GenerateNRanges(100, 1);
        for (auto r : rg.overlappingRanges) {
            benchRanges.push_back(r);
        }
    }

    counters::GlobalCounter::GetInstance()->ResetCount("nodes_visited");
    for (auto _ : state) {
        for (auto r : benchRanges) {
            auto mcs = A(r, treeSize);
            benchmark::DoNotOptimize(mcs);
        }
    }

    state.counters["range_count"] = benchRanges.size();
    state.counters["nodes_visited"] = counters::GlobalCounter::GetInstance()->GetCount("nodes_visited") / state.iterations();
}
BENCHMARK(BM_IntervalTrees_MCSRandomRanges<binary_interval_trees::calculateMinimumCoverageSetForRange, 2>);
BENCHMARK(BM_IntervalTrees_MCSRandomRanges<binary_interval_trees::calculateMinimumCoverageSetForRange, 4>);
BENCHMARK(BM_IntervalTrees_MCSRandomRanges<binary_interval_trees::calculateMinimumCoverageSetForRange, 8>);
BENCHMARK(BM_IntervalTrees_MCSRandomRanges<binary_interval_trees::calculateMinimumCoverageSetForRange, 16>);
BENCHMARK(BM_IntervalTrees_MCSRandomRanges<binary_interval_trees::calculateMinimumCoverageSetForRange, 32>);
BENCHMARK(BM_IntervalTrees_MCSRandomRanges<binary_interval_trees::calculateMinimumCoverageSetForRange, 64>);

BENCHMARK(BM_IntervalTrees_MCSRandomRanges<binary_interval_trees::calculateMinimumCoverageSetForRangeLu, 2>);
BENCHMARK(BM_IntervalTrees_MCSRandomRanges<binary_interval_trees::calculateMinimumCoverageSetForRangeLu, 4>);
BENCHMARK(BM_IntervalTrees_MCSRandomRanges<binary_interval_trees::calculateMinimumCoverageSetForRangeLu, 8>);
BENCHMARK(BM_IntervalTrees_MCSRandomRanges<binary_interval_trees::calculateMinimumCoverageSetForRangeLu, 16>);
BENCHMARK(BM_IntervalTrees_MCSRandomRanges<binary_interval_trees::calculateMinimumCoverageSetForRangeLu, 32>);
BENCHMARK(BM_IntervalTrees_MCSRandomRanges<binary_interval_trees::calculateMinimumCoverageSetForRangeLu, 64>);

BENCHMARK(BM_IntervalTrees_MCSRandomRanges<binary_interval_trees::calculateMinimumCoverageSetForRangeBottomUp, 2>);
BENCHMARK(BM_IntervalTrees_MCSRandomRanges<binary_interval_trees::calculateMinimumCoverageSetForRangeBottomUp, 4>);
BENCHMARK(BM_IntervalTrees_MCSRandomRanges<binary_interval_trees::calculateMinimumCoverageSetForRangeBottomUp, 8>);
BENCHMARK(BM_IntervalTrees_MCSRandomRanges<binary_interval_trees::calculateMinimumCoverageSetForRangeBottomUp, 16>);
BENCHMARK(BM_IntervalTrees_MCSRandomRanges<binary_interval_trees::calculateMinimumCoverageSetForRangeBottomUp, 32>);
BENCHMARK(BM_IntervalTrees_MCSRandomRanges<binary_interval_trees::calculateMinimumCoverageSetForRangeBottomUp, 64>);

// BM_IntervalTrees_calculateMinimumCoverageSetWithIncreasingTreeSize benchmarks the compute time of calculating the minimum

// BM_IntervalTrees_calculateMinimumCoverageSetWithIncreasingTreeSize benchmarks the compute time of calculating the minimum
// coverage set for a range consisting of the two center nodes in the tree. This range require the most computation as
// its MCS consists of these two specific nodes and requires full tree processing from root to leaves.
template<MCSAlgorithm A>
static void BM_IntervalTrees_calculateMinimumCoverageSetWithIncreasingTreeSize(benchmark::State& state) {
    // Center two nodes, can be complex to calculate the MCS for, as both nodes need to cover themselves
    uint64_t maxVal = (1ull << state.range(0)) - 1;
    if (state.range(0) == 64) maxVal = LLONG_MAX - 1;
    binary_interval_trees::range complexRange{maxVal/2, maxVal/2 + 1};

    // Simpler range to compute the MCS for, its just the parent node
    // binary_interval_trees::range<uint64_t> simpleRange{0, 1};

    counters::GlobalCounter::GetInstance()->ResetCount("nodes_visited");
    for (auto _ : state) {
        auto res = A(complexRange, state.range(0));
        benchmark::DoNotOptimize(res);
    }
    state.SetComplexityN(state.range(0));

    state.counters["nodes_visited"] = counters::GlobalCounter::GetInstance()->GetCount("nodes_visited") / state.iterations();
}
BENCHMARK(BM_IntervalTrees_calculateMinimumCoverageSetWithIncreasingTreeSize<binary_interval_trees::calculateMinimumCoverageSetForRange>)->RangeMultiplier(2)->Range(2, 64)->Complexity();
BENCHMARK(BM_IntervalTrees_calculateMinimumCoverageSetWithIncreasingTreeSize<binary_interval_trees::calculateMinimumCoverageSetForRangeLu>)->RangeMultiplier(2)->Range(2, 64)->Complexity();
BENCHMARK(BM_IntervalTrees_calculateMinimumCoverageSetWithIncreasingTreeSize<binary_interval_trees::calculateMinimumCoverageSetForRangeBottomUp>)->RangeMultiplier(2)->Range(2, 64)->Complexity();

// BM_IntervalTrees_calculateMinimumCoverageSetWithIncreasingRangeSize benchmarks the compute time of calculating the minimum
// coverage set as this range grows. This is in a 64 bit sized tree.
template<MCSAlgorithm A> void BM_IntervalTrees_calculateMinimumCoverageSetWithIncreasingRangeSize(benchmark::State& state) {
    uint64_t lRVal = 1;
    uint64_t rRVal = (uint64_t)1 << state.range(0);
    if (state.range(0) == 64) rRVal = ULLONG_MAX - 1;
    for (auto _ : state) {
        auto res = A({lRVal, rRVal}, 64);
        benchmark::DoNotOptimize(res);
    }
    state.SetComplexityN(state.range(0));
}
BENCHMARK_TEMPLATE(BM_IntervalTrees_calculateMinimumCoverageSetWithIncreasingRangeSize, binary_interval_trees::calculateMinimumCoverageSetForRange)->RangeMultiplier(2)->Range(1, 64)->Complexity();
BENCHMARK_TEMPLATE(BM_IntervalTrees_calculateMinimumCoverageSetWithIncreasingRangeSize, binary_interval_trees::calculateMinimumCoverageSetForRangeLu)->RangeMultiplier(2)->Range(1, 64)->Complexity();
BENCHMARK_TEMPLATE(BM_IntervalTrees_calculateMinimumCoverageSetWithIncreasingRangeSize, binary_interval_trees::calculateMinimumCoverageSetForRangeBottomUp)->RangeMultiplier(2)->Range(1, 64)->Complexity();

binary_interval_trees::range<uint64_t> generateRange(uint64_t max) {
    std::random_device rd;  // Seed for randomness
    std::mt19937_64 gen(rd());  // 64-bit Mersenne Twister RNG
    std::uniform_int_distribution<uint64_t> minDist(0, max/2);
    std::uniform_int_distribution<uint64_t> maxDist(max/2+1, max);

    return {minDist(gen), maxDist(gen)};
};

template <MCSAlgorithm A> void BM_IntervalTrees_CalculateMCSRandomRanges(benchmark::State& state) {
    uint64_t max = ((uint64_t)1 << state.range(0))-1;
    if (state.range(0) == 64) max = ULLONG_MAX-1;
    for (auto _ : state) {
        state.PauseTiming();
        binary_interval_trees::range r = generateRange(max);
        state.ResumeTiming();
        auto res = A(r, 64);
    }
}
// BENCHMARK_TEMPLATE(BM_IntervalTrees_CalculateMCSRandomRanges, binary_interval_trees::calculateMinimumCoverageSetForRange)->RangeMultiplier(2)->Range(2, 64);
BENCHMARK_TEMPLATE(BM_IntervalTrees_CalculateMCSRandomRanges, binary_interval_trees::calculateMinimumCoverageSetForRangeLu)->RangeMultiplier(2)->Range(2, 64);

// This benchmark checks whether binary search is useful for ranges that should benefit from it. This means ranges [a, b]
// whose MCS consists of a single node which is in the coverage set of node a. Binary search should be quicker in finding
// this node.
template <MCSAlgorithm A> void BM_IntervalTrees_MCSBinarySearchRanges(benchmark::State& state) {
    uint64_t max = ((uint64_t)1 << state.range(0))-1;
    if (state.range(0) == 64) max = ULLONG_MAX-1;
    for (auto _ : state) {
        auto res = A({(uint64_t)0, max/2}, 64); // The max value of tree max/2 should lead to a MCS that consists of just a single node
        benchmark::DoNotOptimize(res);
    }
    state.SetComplexityN(state.range(0));
}
BENCHMARK_TEMPLATE(BM_IntervalTrees_MCSBinarySearchRanges, binary_interval_trees::calculateMinimumCoverageSetForRange)->RangeMultiplier(2)->Range(2, 64)->Complexity();
BENCHMARK_TEMPLATE(BM_IntervalTrees_MCSBinarySearchRanges, binary_interval_trees::calculateMinimumCoverageSetForRangeLu)->RangeMultiplier(2)->Range(2, 64)->Complexity();
