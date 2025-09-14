#include "benchmark/benchmark.h"
#include "query_manager.hpp"
#include "private/seeding/keys.hpp"
#include "private/seeding/range_generator_seeds.hpp"
#include "private/range_generator.h"

template<bloom_filters::BLOOMFILTER_TYPE BT>
void BM_QueryManager_EncryptBloomFilter(benchmark::State& state) {
    // Create QueryManager
    BF_EDS_NC::QueryManager qm(ULLONG_MAX);
    qm.LoadKeys(seeds::keys_64_bit[0], seeds::keys_64_bit[1]);

    // Create RangeGenerator
    range_generator::RangeGenerator<uint64_t> rg(0, ULLONG_MAX-1, &seeds::range_gen_seeds[0]);
    rg.GenerateNRanges(1, 1);

    for (auto _ : state) {
        auto EBF = qm.CreateEBF<BT>(100, rg.R);
    }
}
BENCHMARK(BM_QueryManager_EncryptBloomFilter<bloom_filters::BASIC>);
BENCHMARK(BM_QueryManager_EncryptBloomFilter<bloom_filters::BLOCKED>);
BENCHMARK(BM_QueryManager_EncryptBloomFilter<bloom_filters::BLOCKED_ONE_BUCKET>);
