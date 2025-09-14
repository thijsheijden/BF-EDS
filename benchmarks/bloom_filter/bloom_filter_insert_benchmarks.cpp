#include "benchmark/benchmark.h"

#include "bloom_filter/bloom_filter.hpp"
#include "bloom_filter/256_bit_blocked_bloom_filter.hpp"
#include "bloom_filter/split_block_bloom_filter_no_multiply_shift_hash.hpp"
#include "bloom_filter/blocked_bloom_filter_one_bucket.hpp"

#include "hash_functions/highwayhash.hpp"

#include "query_manager.hpp"
#include "private/BF_EDS_NC_p.hpp"
#include "private/seeding/range_generator_seeds.hpp"
#include "private/seeding/keys.hpp"
#include "private/range_generator.h"

template<bloom_filters::BLOOMFILTER_TYPE BT>
std::unique_ptr<bloom_filters::BloomFilter> createBF() {
    switch (BT) {
        case bloom_filters::BASIC:
            return std::unique_ptr<bloom_filters::BloomFilter>(new bloom_filters::BasicBloomFilter(8192, 8, hash_functions::Highwayhash));
        case bloom_filters::BLOCKED_PARQUET:
            return std::unique_ptr<bloom_filters::BloomFilter>(new bloom_filters::BlockedBloomFilterParquet(8192));
        case bloom_filters::SPLIT_BLOCK_NO_MULTIPLY_SHIFT:
            return std::unique_ptr<bloom_filters::BloomFilter>(new bloom_filters::SplitBlockBloomFilterNoMultiplyShiftHash(8192));
        case bloom_filters::BLOCKED_ONE_BUCKET:
            return std::unique_ptr<bloom_filters::BloomFilter>(new bloom_filters::BlockedBloomFilterOneBucket(8192, 8, hash_functions::Highwayhash));
    }
}

template<bloom_filters::BLOOMFILTER_TYPE BT>
void BM_BloomFilters_Insert(benchmark::State& state) {
    auto k1 = BF_EDS_NC::hexStringToKey(seeds::keys_64_bit[0]);
    auto bf = createBF<BT>();

    // Insert the seed
    std::array<uint8_t, 8> buff{};
    memcpy(&buff[0], &seeds::range_gen_seeds[state.range(0)], 8);

    for (auto _ : state) {
        bf.get()->insert(buff.data(), 8, k1.k.get(), k1.len);
    }
}
//BENCHMARK(BM_BloomFilters_Insert<bloom_filters::BASIC>)->DenseRange(0, seeds::range_gen_seeds.size()-1, 1);
//BENCHMARK(BM_BloomFilters_Insert<bloom_filters::BLOCKED_PARQUET>)->DenseRange(0, seeds::range_gen_seeds.size()-1, 1);
//BENCHMARK(BM_BloomFilters_Insert<bloom_filters::BLOCKED_ONE_BUCKET>)->DenseRange(0, seeds::range_gen_seeds.size()-1, 1);
BENCHMARK(BM_BloomFilters_Insert<bloom_filters::SPLIT_BLOCK_NO_MULTIPLY_SHIFT>)->DenseRange(0, seeds::range_gen_seeds.size()-1, 1);

template<bloom_filters::BLOOMFILTER_TYPE BT>
void BM_BloomFilters_Check(benchmark::State& state) {
    auto k1 = BF_EDS_NC::hexStringToKey(seeds::keys_64_bit[0]);
    auto bf = createBF<BT>();

    // Check the seed
    std::array<uint8_t, 8> buff{};
    memcpy(&buff[0], &seeds::range_gen_seeds[state.range(0)], 8);

    for (auto _ : state) {
        bf.get()->check(buff.data(), 8, k1.k.get(), k1.len);
    }
}
//BENCHMARK(BM_BloomFilters_Check<bloom_filters::BASIC>)->DenseRange(0, seeds::range_gen_seeds.size()-1, 1);
//BENCHMARK(BM_BloomFilters_Check<bloom_filters::BLOCKED_PARQUET>)->DenseRange(0, seeds::range_gen_seeds.size()-1, 1);
//BENCHMARK(BM_BloomFilters_Check<bloom_filters::BLOCKED_ONE_BUCKET>)->DenseRange(0, seeds::range_gen_seeds.size()-1, 1);
BENCHMARK(BM_BloomFilters_Check<bloom_filters::SPLIT_BLOCK_NO_MULTIPLY_SHIFT>)->DenseRange(0, seeds::range_gen_seeds.size()-1, 1);

// Benchmark that measures the check duration when querying (which would require no hashing)
template<bloom_filters::BLOOMFILTER_TYPE BT, int block_overlaps, BF_EDS_NC::BF_ENCRYPTION_METHOD ENC>
void BM_BloomFilters_QueryCheck(benchmark::State& state) {
    auto qm = BF_EDS_NC::QueryManager(ULLONG_MAX - 1);
    qm.SetBloomFilterSettings(8192, 6, hash_functions::Highwayhash64);
    if (BT == bloom_filters::BLOCKED_ONE_BUCKET) {
        qm.SetBloomFilterSettings( 8192, 6, hash_functions::Highwayhash64);
    } else if (BT == bloom_filters::SPLIT_BLOCK_NO_MULTIPLY_SHIFT || BT == bloom_filters::BLOCKED_PARQUET) {
        qm.SetBloomFilterSettings(8192, 8, hash_functions::Highwayhash64);
    }
    qm.SetF1(hash_functions::Highwayhash64);
    qm.SetF2(hash_functions::Highwayhash64);
    qm.LoadKeys(seeds::keys_64_bit[0], seeds::keys_64_bit[1]);

    int64_t seed = seeds::range_gen_seeds[state.range(0)];
    auto rg = range_generator::RangeGenerator<uint64_t>(0, ULLONG_MAX - 1, &seed);
    rg.GenerateNRanges(1, block_overlaps);

    auto EBF = qm.CreateEBF<BT>(0, rg.R, ENC);
    BF_EDS_NC::QueryToken tok;
    if (block_overlaps) {
        tok = qm.CreateQueryToken<BT>(rg.overlappingRanges[0], true);
    } else {
        tok = qm.CreateQueryToken<BT>(rg.nonOverlappingRanges[0], true);
    }

    for (int i = 0; i < 9; i++) {
        counters::GlobalCounter::GetInstance()->ResetCount(std::format("{}", i));
    }
    counters::GlobalCounter::GetInstance()->ResetCount("f2_invocs");

    for (auto _ : state) {
        benchmark::DoNotOptimize(qm.Query<BT>(tok, EBF, 0, ENC));
    }

    state.counters["f2_invocs"] = counters::GlobalCounter::GetInstance()->GetCount("f2_invocs") / state.iterations();
    for (int i = 0; i < 9; i++) {
        state.counters[std::format("elem_{}_matched", i)] = counters::GlobalCounter::GetInstance()->GetCount(std::format("{}", i))/state.iterations();
    }
}

// Non-overlapping and overlapping queries with no encryption
// BENCHMARK(BM_BloomFilters_QueryCheck<bloom_filters::BASIC, 0, BF_EDS_NC::NONE>)->DenseRange(0, seeds::range_gen_seeds.size()-1, 2);
// BENCHMARK(BM_BloomFilters_QueryCheck<bloom_filters::BLOCKED_ONE_BUCKET, 0, BF_EDS_NC::NONE>)->DenseRange(0, seeds::range_gen_seeds.size()-1, 2);
// BENCHMARK(BM_BloomFilters_QueryCheck<bloom_filters::SPLIT_BLOCK_NO_MULTIPLY_SHIFT, 0, BF_EDS_NC::NONE>)->DenseRange(0, seeds::range_gen_seeds.size()-1, 2);

// BENCHMARK(BM_BloomFilters_QueryCheck<bloom_filters::BASIC, 1, BF_EDS_NC::NONE>)->DenseRange(0, seeds::range_gen_seeds.size()-1, 2);
// BENCHMARK(BM_BloomFilters_QueryCheck<bloom_filters::BLOCKED_ONE_BUCKET, 1, BF_EDS_NC::NONE>)->DenseRange(0, seeds::range_gen_seeds.size()-1, 2);
// BENCHMARK(BM_BloomFilters_QueryCheck<bloom_filters::SPLIT_BLOCK_NO_MULTIPLY_SHIFT, 1, BF_EDS_NC::NONE>)->DenseRange(0, seeds::range_gen_seeds.size()-1, 2);

// Non-overlapping and overlapping queries with encryption
BENCHMARK(BM_BloomFilters_QueryCheck<bloom_filters::BASIC, 0, BF_EDS_NC::XOR>)->DenseRange(0, seeds::range_gen_seeds.size()-1, 2);
// BENCHMARK(BM_BloomFilters_QueryCheck<bloom_filters::BLOCKED_ONE_BUCKET, 0, BF_EDS_NC::XOR>)->DenseRange(0, seeds::range_gen_seeds.size()-1, 2);
// BENCHMARK(BM_BloomFilters_QueryCheck<bloom_filters::BLOCKED_PARQUET, 0, BF_EDS_NC::XOR>)->DenseRange(0, seeds::range_gen_seeds.size()-1, 2);

BENCHMARK(BM_BloomFilters_QueryCheck<bloom_filters::BASIC, 1, BF_EDS_NC::XOR>)->DenseRange(0, seeds::range_gen_seeds.size()-1, 2);
// BENCHMARK(BM_BloomFilters_QueryCheck<bloom_filters::BLOCKED_ONE_BUCKET, 1, BF_EDS_NC::XOR>)->DenseRange(0, seeds::range_gen_seeds.size()-1, 2);
// BENCHMARK(BM_BloomFilters_QueryCheck<bloom_filters::BLOCKED_PARQUET, 1, BF_EDS_NC::XOR>)->DenseRange(0, seeds::range_gen_seeds.size()-1, 2);