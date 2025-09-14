#include "benchmark/benchmark.h"
#include "private/range_generator.h"
#include "query_manager.hpp"
#include "init_ORE_params.hpp"

// MARK: Creation of query tokens
template<bloom_filters::BLOOMFILTER_TYPE BT>
void BM_ExistingSchemesComparison_TokenCreation(benchmark::State& state) {
    auto rg = range_generator::RangeGenerator<uint64_t>(0, ULLONG_MAX-1);
    BF_EDS_NC::QueryManager qm(ULLONG_MAX);

    for (auto _ : state) {
        // Create query token
        auto tok = qm.CreateQueryToken<BT>(rg.R);
        benchmark::DoNotOptimize(tok);
    }
}
BENCHMARK(BM_ExistingSchemesComparison_TokenCreation<bloom_filters::BASIC>);
BENCHMARK(BM_ExistingSchemesComparison_TokenCreation<bloom_filters::BLOCKED>);
BENCHMARK(BM_ExistingSchemesComparison_TokenCreation<bloom_filters::BLOCKED_ONE_BUCKET>);

void BM_ExistingSchemesComparison_TokenCreationORE(benchmark::State& state) {
    auto rg = range_generator::RangeGenerator<uint64_t>(0, ULLONG_MAX-1);

    for (auto _ : state) {
        auto tok = ORE_benchmarking::OREEncrypt(rg.R);
        benchmark::DoNotOptimize(tok);
    }
}
BENCHMARK(BM_ExistingSchemesComparison_TokenCreationORE);

void BM_ExistingSchemesComparison_TokenCreationOREBlk(benchmark::State& state) {
    auto rg = range_generator::RangeGenerator<uint64_t>(0, ULLONG_MAX-1);

    for (auto _ : state) {
        auto tok = ORE_benchmarking::OREBlkEncrypt(rg.R);
        benchmark::DoNotOptimize(tok);
    }
}
BENCHMARK(BM_ExistingSchemesComparison_TokenCreationOREBlk);
