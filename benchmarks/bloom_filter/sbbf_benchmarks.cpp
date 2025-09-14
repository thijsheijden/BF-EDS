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
void BM_BloomFilters_SBBFQuery(benchmark::State& state) {
    auto k1 = BF_EDS_NC::hexStringToKey(seeds::keys_64_bit[0]);
    auto bf = createBF<BT>();

    // Check the seed
    std::array<uint8_t, 8> buff{};
    memcpy(&buff[0], &seeds::range_gen_seeds[state.range(0)], 8);

    for (auto _ : state) {
        bf.get()->check(buff.data(), 8, k1.k.get(), k1.len);
    }
}
//BENCHMARK(BM_BloomFilters_Insert<bloom_filters::BASIC>)->DenseRange(0, seeds::range_gen_seeds.size()-1, 1);
BENCHMARK(BM_BloomFilters_SBBFQuery<bloom_filters::BLOCKED_PARQUET>)->DenseRange(0, seeds::range_gen_seeds.size()-1, 1);
//BENCHMARK(BM_BloomFilters_Insert<bloom_filters::BLOCKED_ONE_BUCKET>)->DenseRange(0, seeds::range_gen_seeds.size()-1, 1);
BENCHMARK(BM_BloomFilters_SBBFQuery<bloom_filters::SPLIT_BLOCK_NO_MULTIPLY_SHIFT>)->DenseRange(0, seeds::range_gen_seeds.size()-1, 1);