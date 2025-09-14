#include "benchmark/benchmark.h"
#include "init_ORE_params.hpp"
#include "private/range_generator.h"
#include "query_manager.hpp"

void BM_ExistingSchemesComparison_EncryptUsingORE(benchmark::State& state) {
    auto rg = range_generator::RangeGenerator<uint64_t>(0, ULLONG_MAX);
    for (auto _ : state) {
        benchmark::DoNotOptimize(ORE_benchmarking::OREEncrypt(rg.R));
    }
}
BENCHMARK(BM_ExistingSchemesComparison_EncryptUsingORE);

void BM_ExistingSchemesComparison_EncryptUsingOREBlk(benchmark::State& state) {
    auto rg = range_generator::RangeGenerator<uint64_t>(0, ULLONG_MAX);
    for (auto _ : state) {
        benchmark::DoNotOptimize(ORE_benchmarking::OREBlkEncrypt(rg.R));
    }
}
BENCHMARK(BM_ExistingSchemesComparison_EncryptUsingOREBlk);

template<bloom_filters::BLOOMFILTER_TYPE BT>
void BM_ExistingSchemesComparison_EncryptUsingBF_EDS_NC(benchmark::State& state) {
    auto rg = range_generator::RangeGenerator<uint64_t>(0, ULLONG_MAX);
    BF_EDS_NC::QueryManager qm(ULLONG_MAX);

    for (auto _ : state) {
        benchmark::DoNotOptimize(qm.CreateEBF<BT>(10, rg.R));
    }
}
BENCHMARK(BM_ExistingSchemesComparison_EncryptUsingBF_EDS_NC<bloom_filters::BASIC>);
BENCHMARK(BM_ExistingSchemesComparison_EncryptUsingBF_EDS_NC<bloom_filters::BLOCKED>);
BENCHMARK(BM_ExistingSchemesComparison_EncryptUsingBF_EDS_NC<bloom_filters::BLOCKED_ONE_BUCKET>);
