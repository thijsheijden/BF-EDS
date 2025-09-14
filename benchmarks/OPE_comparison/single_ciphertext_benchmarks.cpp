#include "benchmark/benchmark.h"
#include "ore_blk.h"
#include "query_manager.hpp"
#include "private/seeding/keys.hpp"

// Benchmarking the generation of a single range ciphertext
// Requires two ORE ciphertexts and a single Bloom filter

void BM_Ciphertext_GenerateORECiphertext32Bits(benchmark::State& state) {
     ore_blk_params blk_params;
     ore_blk_secret_key blk_sk;
     init_ore_blk_params(blk_params, 32, 12);
     ore_blk_setup(blk_sk, blk_params);

     for (auto _ : state) {
          ore_blk_ciphertext ctxt1, ctxt2;
          init_ore_blk_ciphertext(ctxt1, blk_params);
          init_ore_blk_ciphertext(ctxt2, blk_params);
          benchmark::DoNotOptimize(ore_blk_encrypt_ui(ctxt1, blk_sk, 0));
          benchmark::DoNotOptimize(ore_blk_encrypt_ui(ctxt2, blk_sk, ULONG_MAX-1));
     }
}
BENCHMARK(BM_Ciphertext_GenerateORECiphertext32Bits);

void BM_Ciphertext_GenerateORECiphertext64Bits(benchmark::State& state) {
    ore_blk_params blk_params;
    ore_blk_secret_key blk_sk;
    init_ore_blk_params(blk_params, 64, 12);
    ore_blk_setup(blk_sk, blk_params);

    for (auto _ : state) {
        ore_blk_ciphertext ctxt1, ctxt2;
        init_ore_blk_ciphertext(ctxt1, blk_params);
        init_ore_blk_ciphertext(ctxt2, blk_params);
        benchmark::DoNotOptimize(ore_blk_encrypt_ui(ctxt1, blk_sk, 0));
        benchmark::DoNotOptimize(ore_blk_encrypt_ui(ctxt2, blk_sk, ULLONG_MAX-1));
    }
}
BENCHMARK(BM_Ciphertext_GenerateORECiphertext64Bits);

void BM_Ciphertext_GenerateBloomFilterAES(benchmark::State& state) {
    auto qm = BF_EDS_NC::QueryManager(ULLONG_MAX-1);
    qm.LoadKeys(seeds::keys_64_bit[0], seeds::keys_64_bit[1]);
    qm.LoadAESKey(seeds::keys_32_bit[0]);

    for (auto _ : state) {
        auto ebf = qm.CreateEBF<bloom_filters::BLOCKED_PARQUET>(0, {0, ULLONG_MAX-1}, BF_EDS_NC::AES);
        benchmark::DoNotOptimize(ebf);
    }
}
BENCHMARK(BM_Ciphertext_GenerateBloomFilterAES);


void BM_Ciphertext_GenerateBloomFilterXOR(benchmark::State& state) {
    auto qm = BF_EDS_NC::QueryManager(ULLONG_MAX-1);
    qm.LoadKeys(seeds::keys_64_bit[0], seeds::keys_64_bit[1]);
    qm.LoadAESKey(seeds::keys_32_bit[0]);

    for (auto _ : state) {
        auto ebf = qm.CreateEBF<bloom_filters::BLOCKED_PARQUET>(0, {0, ULLONG_MAX-1}, BF_EDS_NC::XOR);
        benchmark::DoNotOptimize(ebf);
    }
}
BENCHMARK(BM_Ciphertext_GenerateBloomFilterXOR);
