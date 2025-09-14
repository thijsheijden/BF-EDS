//#include "benchmark/benchmark.h"
//#include "private/range_generator.h"
//#include "ore.h"
//#include "ore_blk.h"
//#include "binary_interval_trees/binary_interval_trees.hpp"
//#include "BF_EDS_NC.hpp"
//#include "openssl/rand.h"
//#include "hash_functions/SHA256.hpp"
//#include "hash_functions/Blake3.hpp"
//#include "hash_functions/AES.hpp"
//
//// Simple fake data block
//struct dataBlock {
//    binary_interval_trees::range<uint64_t> plaintextRange;
//
//    // These two datastructures will be used for data skipping
//    std::unique_ptr<bloom_filters::BloomFilter>& EBF;
//    binary_interval_trees::range<ore_ciphertext> ORERange;
//    binary_interval_trees::range<ore_blk_ciphertext> OREBlkRange;
//};
//
//// Random range parameters
//int N = 100;
//float overlappingRangesRatio = 0.561;
//int64_t randSeed = 123456789;
//
//// BF_EDS_NC params
//BF_EDS_NC::QueryManager<uint64_t> qm(64, 4096, 5);
//
//// ORE params
//#define ERR_CHECK(x) if(x==-1) {exit(1);};
//ore_params params;
//ore_secret_key sk;
//
//// ORE Block params
//ore_blk_params blk_params;
//ore_blk_secret_key blk_sk;
//
//void genDataBlockAndAddToVec(binary_interval_trees::range<uint64_t> r, std::vector<dataBlock>& v) {
//    // Create EBF
//    auto EBF = qm.createEBFForDataBlock(10, r.min, r.max);
//
//    ore_ciphertext ctxt1, ctxt2;
//    ERR_CHECK(init_ore_ciphertext(ctxt1, params));
//    ERR_CHECK(init_ore_ciphertext(ctxt2, params));
//    ERR_CHECK(ore_encrypt_ui(ctxt1, sk, r.min));
//    ERR_CHECK(ore_encrypt_ui(ctxt2, sk, r.max));
//
//    ore_blk_ciphertext blk_ctxt1, blk_ctxt2;
//    ERR_CHECK(init_ore_blk_ciphertext(blk_ctxt1, blk_params));
//    ERR_CHECK(init_ore_blk_ciphertext(blk_ctxt2, blk_params));
//    ERR_CHECK(ore_blk_encrypt_ui(blk_ctxt1, blk_sk, r.min));
//    ERR_CHECK(ore_blk_encrypt_ui(blk_ctxt2, blk_sk, r.max));
//
//    // Add data block to vector
//    v.push_back({r, EBF, {ctxt1[0], ctxt2[0]}, {blk_ctxt1[0], blk_ctxt2[0]}});
//}
//
//// Generates N random data blocks, each of which contains a random plaintext range as well as this plaintext range encoded
//// using an EBF and a OPE range. Will not
//static std::pair<binary_interval_trees::range<uint64_t>, std::vector<dataBlock>> generateNRandomDataBlocks(int n, float overlappingBlocksRatio, int seed) {
//    auto v = std::vector<dataBlock>();
//
//    // Init ORE params
//    ERR_CHECK(init_ore_params(params, 64, 128));
//    ERR_CHECK(ore_setup(sk, params));
//
//    // Init ORE_bl params
//    ERR_CHECK(init_ore_blk_params(blk_params, 64, 16));
//    ERR_CHECK(ore_blk_setup(blk_sk, blk_params));
//
//    // Instantiate QueryManager keys (should happen only once)
//    qm.generateKeys(64);
//
//    // Generate random ranges
//    auto rg = range_generator::RangeGenerator<uint64_t>(0, ULONG_LONG_MAX-1, &randSeed);
//    rg.GenerateNRanges(n, overlappingBlocksRatio);
//
//    // Create datablocks vector
//    v.reserve(n);
//    for (auto r : rg.overlappingRanges) {
//        genDataBlockAndAddToVec(r, v);
//    }
//    for (auto r : rg.nonOverlappingRanges) {
//        genDataBlockAndAddToVec(r, v);
//    }
//
////    printf("Generated %i data blocks, with %i overlapping blocks\n", n, int(overlappingRangesRatio*float(N)));
//
//    return {rg.R, v};
//}
//
//// MARK: Single data block querying benchmarks
//float singleBlockOverlaps = 0;
//
//// Benchmarks the querying of N datablocks using our novel approach. This benchmark measures only the querying speed, the
//// token generation happens outside.
//void BM_OPEComparison_Query(benchmark::State& state) {
//    auto randData = generateNRandomDataBlocks(1, singleBlockOverlaps, randSeed);
//    auto queryRange = randData.first;
//
//    // Generate query token
//    const auto tok = qm.generateQueryToken(queryRange.min, queryRange.max);
//    for (auto _ : state) {
//        // Perform query
//        benchmark::DoNotOptimize(qm.query(tok, randData.second[0].EBF, 10));
//    }
//}
//BENCHMARK(BM_OPEComparison_Query);
//
//// Benchmarks the querying of N datablocks using ORE
//void BM_OPEComparison_QueryORE(benchmark::State& state) {
//    auto randData = generateNRandomDataBlocks(1, singleBlockOverlaps, randSeed);
//    auto queryRange = randData.first;
//
//    // Generate query token
//    ore_ciphertext ctxt1, ctxt2;
//    ERR_CHECK(init_ore_ciphertext(ctxt1, params));
//    ERR_CHECK(init_ore_ciphertext(ctxt2, params));
//    ERR_CHECK(ore_encrypt_ui(ctxt1, sk, queryRange.min));
//    ERR_CHECK(ore_encrypt_ui(ctxt2, sk, queryRange.max));
//
//    for (auto _ : state) {
//        // Perform query
//        // Check if query range min <= data block max && query range max >= data block min
//        int cmp1, cmp2;
//        ore_compare(&cmp1, ctxt1, randData.second[0].ORERange.max);
//        ore_compare(&cmp2, ctxt2, randData.second[0].ORERange.min);
//        benchmark::DoNotOptimize((cmp1 <= 0) && (cmp2 >= 0));
//    }
//}
//BENCHMARK(BM_OPEComparison_QueryORE);
//
//// Benchmarks the querying of N datablocks using ORE BLK
//void BM_OPEComparison_QueryOREBlk(benchmark::State& state) {
//    auto randData = generateNRandomDataBlocks(1, singleBlockOverlaps, randSeed);
//    auto queryRange = randData.first;
//
//    // Generate query token
//    ore_blk_ciphertext ctxt1, ctxt2;
//    ERR_CHECK(init_ore_blk_ciphertext(ctxt1, blk_params));
//    ERR_CHECK(init_ore_blk_ciphertext(ctxt2, blk_params));
//    ERR_CHECK(ore_blk_encrypt_ui(ctxt1, blk_sk, queryRange.min));
//    ERR_CHECK(ore_blk_encrypt_ui(ctxt2, blk_sk, queryRange.max));
//
//    for (auto _ : state) {
//        // Perform query
//        // Check if query range min <= data block max && query range max >= data block min
//        int cmp1, cmp2;
//        ore_blk_compare(&cmp1, ctxt1, randData.second[0].OREBlkRange.max);
//        ore_blk_compare(&cmp2, ctxt2, randData.second[0].OREBlkRange.min);
//        benchmark::DoNotOptimize((cmp1 <= 0) && (cmp2 >= 0));
//    }
//}
//BENCHMARK(BM_OPEComparison_QueryOREBlk);
//
//void BM_OPEComparison_QueryPlaintext(benchmark::State& state) {
//    auto randData = generateNRandomDataBlocks(1, singleBlockOverlaps, randSeed);
//    auto queryRange = randData.first;
//
//    for (auto _ : state) {
//        // Perform query
//        benchmark::DoNotOptimize(queryRange.min <= randData.second[0].plaintextRange.max && queryRange.max >= randData.second[0].plaintextRange.min);
//    }
//}
//BENCHMARK(BM_OPEComparison_QueryPlaintext);
//
//// MARK: Querying N data blocks
//template<hash_functions::hash_func_signature F1, hash_functions::hash_func_signature F2>
//void BM_OPEComparison_QueryNBlocks(benchmark::State& state) {
//    overlappingRangesRatio = 1.0f/float(state.range(0));
//    auto randData = generateNRandomDataBlocks(N, overlappingRangesRatio, randSeed);
//    auto queryRange = randData.first;
//
//    qm.setF1F2(F1, F2);
//
//    // Generate query token
//    const auto tok = qm.generateQueryToken(queryRange.min, queryRange.max);
//    for (auto _ : state) {
//        for (auto& block : randData.second) {
//            // Perform query
//            benchmark::DoNotOptimize(qm.query(tok, block.EBF, 10));
//        }
//    }
//}
//BENCHMARK_TEMPLATE(BM_OPEComparison_QueryNBlocks, hash_functions::AES256, hash_functions::Blake3)->RangeMultiplier(2)->Range(1, 10);
//BENCHMARK_TEMPLATE(BM_OPEComparison_QueryNBlocks, hash_functions::Blake3, hash_functions::Blake3)->RangeMultiplier(2)->Range(1, 10);
////BENCHMARK_TEMPLATE(BM_OPEComparison_QueryNBlocks, bloom_filters::hash_functions::Murmur3)->RangeMultiplier(2)->Range(1, 10);
//BENCHMARK_TEMPLATE(BM_OPEComparison_QueryNBlocks, hash_functions::AES256, hash_functions::SHA256)->RangeMultiplier(2)->Range(1, 10);
//BENCHMARK_TEMPLATE(BM_OPEComparison_QueryNBlocks, hash_functions::SHA256, hash_functions::SHA256)->RangeMultiplier(2)->Range(1, 10);
////BENCHMARK_TEMPLATE(BM_OPEComparison_QueryNBlocks, bloom_filters::hash_functions::SHA256_deprecated)->RangeMultiplier(2)->Range(1, 10);
////BENCHMARK_TEMPLATE(BM_OPEComparison_QueryNBlocks, bloom_filters::hash_functions::SHA256_cryptopp)->RangeMultiplier(2)->Range(1, 10);
//
//// Benchmarks the querying of N datablocks using ORE
//void BM_OPEComparison_QueryNBlocksORE(benchmark::State& state) {
//    overlappingRangesRatio = 1.0f/float(state.range(0));
//    auto randData = generateNRandomDataBlocks(N, overlappingRangesRatio, randSeed);
//    auto queryRange = randData.first;
//
//    // Generate query token
//    ore_ciphertext ctxt1, ctxt2;
//    ERR_CHECK(init_ore_ciphertext(ctxt1, params));
//    ERR_CHECK(init_ore_ciphertext(ctxt2, params));
//    ERR_CHECK(ore_encrypt_ui(ctxt1, sk, queryRange.min));
//    ERR_CHECK(ore_encrypt_ui(ctxt2, sk, queryRange.max));
//
//    for (auto _ : state) {
//        for (auto& block : randData.second) {
//            // Perform query
//            // Check if query range min <= data block max && query range max >= data block min
//            int cmp1, cmp2;
//            ore_compare(&cmp1, ctxt1, block.ORERange.max);
//            ore_compare(&cmp2, ctxt2, block.ORERange.min);
//            benchmark::DoNotOptimize((cmp1 <= 0) && (cmp2 >= 0));
//        }
//    }
//}
//BENCHMARK(BM_OPEComparison_QueryNBlocksORE)->RangeMultiplier(2)->Range(1, 1);
//
//void BM_OPEComparison_QueryNBlocksOREBlk(benchmark::State& state) {
//    overlappingRangesRatio = 1.0f/float(state.range(0));
//    auto randData = generateNRandomDataBlocks(N, overlappingRangesRatio, randSeed);
//    auto queryRange = randData.first;
//
//    // Generate query token
//    ore_blk_ciphertext ctxt1, ctxt2;
//    ERR_CHECK(init_ore_blk_ciphertext(ctxt1, blk_params));
//    ERR_CHECK(init_ore_blk_ciphertext(ctxt2, blk_params));
//    ERR_CHECK(ore_blk_encrypt_ui(ctxt1, blk_sk, queryRange.min));
//    ERR_CHECK(ore_blk_encrypt_ui(ctxt2, blk_sk, queryRange.max));
//
//    for (auto _ : state) {
//        for (auto& block : randData.second) {
//            // Perform query
//            // Check if query range min <= data block max && query range max >= data block min
//            int cmp1, cmp2;
//            ore_blk_compare(&cmp1, ctxt1, block.OREBlkRange.max);
//            ore_blk_compare(&cmp2, ctxt2, block.OREBlkRange.min);
//            benchmark::DoNotOptimize((cmp1 <= 0) && (cmp2 >= 0));
//        }
//    }
//}
//BENCHMARK(BM_OPEComparison_QueryNBlocksOREBlk)->RangeMultiplier(2)->Range(1, 10);
//
//// MARK: Creation of encrypted metadata (EBF and OPE range)
//void BM_OPEComparison_MetadataEncryption(benchmark::State& state) {
//    auto rg = range_generator::RangeGenerator<uint64_t>(0, ULONG_LONG_MAX-1);
//    for (auto _ : state) {
//        // Create EBF
//        auto EBF = qm.createEBFForDataBlock(10, rg.R.min, rg.R.max);
//        benchmark::DoNotOptimize(EBF);
//    }
//}
//BENCHMARK(BM_OPEComparison_MetadataEncryption);
//
//void BM_OPEComparison_MetadataEncryptionORE(benchmark::State& state) {
//    auto rg = range_generator::RangeGenerator<uint64_t>(0, ULONG_LONG_MAX-1);
//    for (auto _ : state) {
//        // Create ORE metadata
//        ore_ciphertext ctxt1, ctxt2;
//        ERR_CHECK(init_ore_ciphertext(ctxt1, params));
//        ERR_CHECK(init_ore_ciphertext(ctxt2, params));
//        benchmark::DoNotOptimize(ore_encrypt_ui(ctxt1, sk, rg.R.min));
//        benchmark::DoNotOptimize(ore_encrypt_ui(ctxt2, sk, rg.R.max));
//    }
//}
//BENCHMARK(BM_OPEComparison_MetadataEncryptionORE);
//
//// MARK: Creation of query tokens
//void BM_OPEComparison_TokenCreation(benchmark::State& state) {
//    auto rg = range_generator::RangeGenerator<uint64_t>(0, ULONG_LONG_MAX-1);
//    for (auto _ : state) {
//        // Create query token
//        auto tok = qm.generateQueryToken(rg.R.min, rg.R.max);
//        benchmark::DoNotOptimize(tok);
//    }
//}
//BENCHMARK(BM_OPEComparison_TokenCreation);
//
//void BM_OPEComparison_TokenCreationORE(benchmark::State& state) {
//    auto rg = range_generator::RangeGenerator<uint64_t>(0, ULONG_LONG_MAX-1);
//    for (auto _ : state) {
//        // Create query token
//        ore_ciphertext ctxt1, ctxt2;
//        ERR_CHECK(init_ore_ciphertext(ctxt1, params));
//        ERR_CHECK(init_ore_ciphertext(ctxt2, params));
//        ERR_CHECK(ore_encrypt_ui(ctxt1, sk, rg.R.min));
//        ERR_CHECK(ore_encrypt_ui(ctxt2, sk, rg.R.max));
//
//        binary_interval_trees::range<ore_ciphertext> tok = {
//                ctxt1[0],
//                ctxt2[0],
//        };
//        benchmark::DoNotOptimize(tok);
//    }
//}
//BENCHMARK(BM_OPEComparison_TokenCreationORE);
//
//// TODO: Benchmark the performance of generating the data blocks (generating EBF vs OPE metadata)
//// TODO: Benchmark the performance of generating query tokens (generating tok vs OPE)
//// TODO: Benchmark the data block skipping performance (how fast can N data blocks be skipped using tok vs OPE token)
//
