#include "benchmark/benchmark.h"
#include "query_manager.hpp"
#include "private/seeding/range_generator_seeds.hpp"
#include "private/seeding/keys.hpp"
#include "private/range_generator.h"
#include "init_ORE_params.hpp"

// Benchmarks the querying of N datablocks using our novel approach. This benchmark measures only the querying speed, the
// token generation happens outside.
template<bloom_filters::BLOOMFILTER_TYPE BT, int blockOverlaps>
void BM_ExistingSchemesComparison_Query(benchmark::State& state) {
    range_generator::RangeGenerator<uint64_t> rg(0, ULLONG_MAX, &seeds::range_gen_seeds[0]);
    rg.GenerateNRanges(1, blockOverlaps);

    // Create query manager & EBF
    BF_EDS_NC::QueryManager qm(ULLONG_MAX);
    qm.LoadKeys(seeds::keys_64_bit[0], seeds::keys_64_bit[1]);
    auto EBF = qm.CreateEBF<BT>(10, rg.R);

    // Generate query token
    BF_EDS_NC::QueryToken tok;
    blockOverlaps ? tok = qm.CreateQueryToken<BT>(rg.overlappingRanges[0]) : qm.CreateQueryToken<BT>(rg.nonOverlappingRanges[0]);

    for (auto _ : state) {
        // Perform query
        benchmark::DoNotOptimize(qm.Query<BT>(tok, EBF, 10));
    }
}
BENCHMARK(BM_ExistingSchemesComparison_Query<bloom_filters::BASIC, 0>);
BENCHMARK(BM_ExistingSchemesComparison_Query<bloom_filters::BASIC, 1>);
BENCHMARK(BM_ExistingSchemesComparison_Query<bloom_filters::BLOCKED, 0>);
BENCHMARK(BM_ExistingSchemesComparison_Query<bloom_filters::BLOCKED, 1>);
BENCHMARK(BM_ExistingSchemesComparison_Query<bloom_filters::BLOCKED_ONE_BUCKET, 0>);
BENCHMARK(BM_ExistingSchemesComparison_Query<bloom_filters::BLOCKED_ONE_BUCKET, 1>);

// Benchmarks the querying of N datablocks using ORE
template<int blockOverlaps>
void BM_ExistingSchemesComparison_OPEQuery(benchmark::State& state) {
    range_generator::RangeGenerator<uint64_t> rg(0, ULLONG_MAX, &seeds::range_gen_seeds[0]);
    rg.GenerateNRanges(1, blockOverlaps);

    // Generate query token
    binary_interval_trees::range<uint64_t> queryRange = blockOverlaps ? rg.overlappingRanges[0] : rg.nonOverlappingRanges[0];
    auto queryToken= ORE_benchmarking::OREEncrypt(queryRange);

    // Generate block data
    auto blockToken = ORE_benchmarking::OREEncrypt(rg.R);

    for (auto _ : state) {
        // Perform query
        // Check if query range min <= data block max && query range max >= data block min
        int cmp1, cmp2;
        ore_compare(&cmp1, queryToken.min, blockToken.min);
        ore_compare(&cmp2, queryToken.max, blockToken.max);
        benchmark::DoNotOptimize((cmp1 <= 0) && (cmp2 >= 0));
    }
}
BENCHMARK(BM_ExistingSchemesComparison_OPEQuery<0>);
BENCHMARK(BM_ExistingSchemesComparison_OPEQuery<1>);

// Benchmarks the querying of N datablocks using ORE BLK
template<int blockOverlaps>
void BM_ExistingSchemesComparison_BlkOPEQuery(benchmark::State& state) {
    range_generator::RangeGenerator<uint64_t> rg(0, ULLONG_MAX, &seeds::range_gen_seeds[0]);
    rg.GenerateNRanges(1, blockOverlaps);

    // Generate query token
    binary_interval_trees::range<uint64_t> queryRange = blockOverlaps ? rg.overlappingRanges[0] : rg.nonOverlappingRanges[0];
    auto queryToken= ORE_benchmarking::OREBlkEncrypt(queryRange);

    // Generate block data
    auto blockToken = ORE_benchmarking::OREBlkEncrypt(rg.R);

    for (auto _ : state) {
        // Perform query
        // Check if query range min <= data block max && query range max >= data block min
        int cmp1, cmp2;
        ore_blk_compare(&cmp1, queryToken.min, blockToken.min);
        ore_blk_compare(&cmp2, queryToken.max, blockToken.max);
        benchmark::DoNotOptimize((cmp1 <= 0) && (cmp2 >= 0));
    }
}
BENCHMARK(BM_ExistingSchemesComparison_BlkOPEQuery<0>);
BENCHMARK(BM_ExistingSchemesComparison_BlkOPEQuery<1>);

template<int blockOverlaps>
void BM_OPEComparison_QueryPlaintext(benchmark::State& state) {
    range_generator::RangeGenerator<uint64_t> rg(0, ULLONG_MAX, &seeds::range_gen_seeds[0]);
    rg.GenerateNRanges(1, blockOverlaps);
    binary_interval_trees::range<uint64_t> queryRange = blockOverlaps ? rg.overlappingRanges[0] : rg.nonOverlappingRanges[0];

    for (auto _ : state) {
        // Perform query
        benchmark::DoNotOptimize(queryRange.min <= rg.R.max && queryRange.max >= rg.R.min);
    }
}
BENCHMARK(BM_OPEComparison_QueryPlaintext<0>);
BENCHMARK(BM_OPEComparison_QueryPlaintext<1>);