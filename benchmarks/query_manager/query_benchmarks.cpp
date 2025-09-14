#include "benchmark/benchmark.h"
#include "private/seeding/range_generator_seeds.hpp"
#include "private/seeding/keys.hpp"
#include "private/range_generator.h"
#include "query_manager.hpp"

template<bloom_filters::BLOOMFILTER_TYPE BT>
void BM_QueryManager_Query100NonOverlappingBlocks(benchmark::State& state) {
    range_generator::RangeGenerator<uint64_t> rg(0, ULLONG_MAX-1, &seeds::range_gen_seeds[state.range(0)]);
    rg.GenerateNRanges(100, 0);

    BF_EDS_NC::QueryManager qm(ULLONG_MAX);
    qm.LoadKeys(seeds::keys_64_bit[(state.range(0)) % seeds::keys_64_bit.size()], seeds::keys_64_bit[(state.range(0)+1) % seeds::keys_64_bit.size()]);
    std::vector<std::unique_ptr<bloom_filters::BloomFilter>> EBFs;
    EBFs.reserve(100);
    for (auto r : rg.nonOverlappingRanges) {
        EBFs.emplace_back(qm.CreateEBF<BT>(100, r));
    }
    auto qToken = qm.CreateQueryToken<BT>(rg.R, false);

    for (auto _ : state) {
        for (auto& EBF : EBFs) {
            benchmark::DoNotOptimize(qm.Query<BT>(qToken, EBF, 100));
        }
    }
}
BENCHMARK(BM_QueryManager_Query100NonOverlappingBlocks<bloom_filters::BASIC>)->DenseRange(0, seeds::range_gen_seeds.size()-1, 5);
BENCHMARK(BM_QueryManager_Query100NonOverlappingBlocks<bloom_filters::BLOCKED>)->DenseRange(0, seeds::range_gen_seeds.size()-1, 5);
BENCHMARK(BM_QueryManager_Query100NonOverlappingBlocks<bloom_filters::BLOCKED_ONE_BUCKET>)->DenseRange(0, seeds::range_gen_seeds.size()-1, 5);
BENCHMARK(BM_QueryManager_Query100NonOverlappingBlocks<bloom_filters::BLOCKED_PARQUET>)->DenseRange(0, seeds::range_gen_seeds.size()-1, 5);

template<bloom_filters::BLOOMFILTER_TYPE BT>
void BM_QueryManager_Query100OverlappingBlocks(benchmark::State& state) {
    range_generator::RangeGenerator<uint64_t> rg(0, ULLONG_MAX-1, &seeds::range_gen_seeds[state.range(0)]);
    rg.GenerateNRanges(100, 1);

    BF_EDS_NC::QueryManager qm(ULLONG_MAX);
    qm.LoadKeys(seeds::keys_64_bit[(state.range(0)) % seeds::keys_64_bit.size()], seeds::keys_64_bit[(state.range(0)+1) % seeds::keys_64_bit.size()]);
    std::vector<std::unique_ptr<bloom_filters::BloomFilter>> EBFs;
    EBFs.reserve(100);
    for (auto r : rg.overlappingRanges) {
        EBFs.emplace_back(qm.CreateEBF<BT>(100, r));
    }
    auto qToken = qm.CreateQueryToken<BT>(rg.R, false);

    for (auto _ : state) {
        for (auto& EBF : EBFs) {
            benchmark::DoNotOptimize(qm.Query<BT>(qToken, EBF, 100));
        }
    }
}
BENCHMARK(BM_QueryManager_Query100OverlappingBlocks<bloom_filters::BASIC>)->DenseRange(0, seeds::range_gen_seeds.size()-1, 5);
BENCHMARK(BM_QueryManager_Query100OverlappingBlocks<bloom_filters::BLOCKED>)->DenseRange(0, seeds::range_gen_seeds.size()-1, 5);
BENCHMARK(BM_QueryManager_Query100OverlappingBlocks<bloom_filters::BLOCKED_ONE_BUCKET>)->DenseRange(0, seeds::range_gen_seeds.size()-1, 5);
BENCHMARK(BM_QueryManager_Query100OverlappingBlocks<bloom_filters::BLOCKED_PARQUET>)->DenseRange(0, seeds::range_gen_seeds.size()-1, 5);

template<BF_EDS_NC::BF_ENCRYPTION_METHOD E, int overlapping>
void BM_QueryManager_QueryEBF(benchmark::State& state) {
    int rangeCount = 1000;

    range_generator::RangeGenerator<uint64_t> rg(0, ULLONG_MAX-1, &seeds::range_gen_seeds[state.range(0)]);
    rg.GenerateNRanges(rangeCount, overlapping);

    auto aes_key = BF_EDS_NC::generateKey(32);
    auto aes_key_hex = BF_EDS_NC::exportKeyAsHex(aes_key);

    BF_EDS_NC::QueryManager qm(ULLONG_MAX - 1);
    qm.SetBloomFilterSettings(8192, 8, hash_functions::Highwayhash64);
    qm.SetF1(hash_functions::Highwayhash64);
    qm.SetF2(hash_functions::Highwayhash64);
    qm.LoadAESKey(aes_key_hex);
    qm.LoadKeys(seeds::keys_64_bit[0], seeds::keys_64_bit[1]);
    std::vector<std::unique_ptr<bloom_filters::BloomFilter>> EBFs;
    EBFs.reserve(rangeCount);
    for (auto r : rg.overlappingRanges) {
        EBFs.emplace_back(qm.CreateEBF<bloom_filters::BLOCKED_PARQUET>(100, r, E));
    }
    for (auto r : rg.nonOverlappingRanges) {
        EBFs.emplace_back(qm.CreateEBF<bloom_filters::BLOCKED_PARQUET>(100, r, E));
    }
    auto qToken = qm.CreateQueryToken<bloom_filters::BLOCKED_PARQUET>(rg.R, false);

    for (auto _ : state) {
        for (auto& EBF : EBFs) {
            if (E == BF_EDS_NC::AES) {
                qm.DecryptEncryptedBF<bloom_filters::BLOCKED_PARQUET>(aes_key, EBF);
            }

            auto res = qm.Query<bloom_filters::BLOCKED_PARQUET>(qToken, EBF, 100, E);
            benchmark::DoNotOptimize(res);
        }
    }

    state.counters["range_count"] = rangeCount;
}
BENCHMARK(BM_QueryManager_QueryEBF<BF_EDS_NC::NONE, 0>)->DenseRange(0, seeds::range_gen_seeds.size()-1, 1)->Iterations(1);
BENCHMARK(BM_QueryManager_QueryEBF<BF_EDS_NC::AES, 0>)->DenseRange(0, seeds::range_gen_seeds.size()-1, 1)->Iterations(1);
BENCHMARK(BM_QueryManager_QueryEBF<BF_EDS_NC::XOR, 0>)->DenseRange(0, seeds::range_gen_seeds.size()-1, 1)->Iterations(1);

BENCHMARK(BM_QueryManager_QueryEBF<BF_EDS_NC::NONE, 1>)->DenseRange(0, seeds::range_gen_seeds.size()-1, 1)->Iterations(1);
BENCHMARK(BM_QueryManager_QueryEBF<BF_EDS_NC::AES, 1>)->DenseRange(0, seeds::range_gen_seeds.size()-1, 1)->Iterations(1);
BENCHMARK(BM_QueryManager_QueryEBF<BF_EDS_NC::XOR, 1>)->DenseRange(0, seeds::range_gen_seeds.size()-1, 1)->Iterations(1);
