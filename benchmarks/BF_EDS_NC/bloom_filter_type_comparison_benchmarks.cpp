//#include "benchmark/benchmark.h"
//#include "private/range_generator.h"
//#include "private/global_counter.hpp"
//#include "private/seeding/range_generator_seeds.hpp"
//#include "private/seeding/keys.hpp"
//#include "query_manager.hpp"
//#include "hash_functions/siphash.hpp"
//#include "hash_functions/highwayhash.hpp"
//
//int64_t rand_bf_comparison_seed = 1235466;
//
///**
// * Benchmarks the querying of a single data block
// */
//template<bloom_filters::BLOOMFILTER_TYPE BT, hash_functions::hash_func_signature bfHf, hash_functions::hash_func_signature F1, hash_functions::hash_func_signature F2>
//void BM_BFComparison_QueryOverlappingRange(benchmark::State& state) {
//    // Generate query range
//    auto rg = range_generator::RangeGenerator<uint64_t>(0, ULONG_LONG_MAX-1, &seeds::range_gen_seeds[state.range(0)]);
//    rg.GenerateNRanges(1, 1);
//
//    // Create query manager and set values
//    BF_EDS_NC::QueryManager qm(ULONG_LONG_MAX);
//    qm.SetBloomFilterSettings(4096, 6, bfHf);
//    qm.SetF1(F1);
//    qm.SetF2(F2);
//    qm.LoadKeys(seeds::keys_64_bit[state.range(0) % seeds::keys_64_bit.size()], seeds::keys_64_bit[(state.range(0)+1) % seeds::keys_64_bit.size()]);
//
//    // Create EBF and query token
//    auto EBF = qm.CreateEBF<BT>(10, rg.overlappingRanges[0]);
//    auto queryToken = qm.CreateQueryToken<BT>(rg.R);
//    counters::GlobalCounter::GetInstance()->ResetCount("F2");
//
//    for (auto _ : state) {
//        // Perform query
//        qm.Query<BT>(queryToken, EBF, 10);
//    }
//
//    state.counters["f2_invocations"] = (counters::GlobalCounter::GetInstance()->GetCount("F2"))/state.iterations();
//    counters::GlobalCounter::GetInstance()->ResetCount("F2");
//}
//BENCHMARK(BM_BFComparison_QueryOverlappingRange<bloom_filters::BASIC, hash_functions::Siphash, hash_functions::Siphash, hash_functions::Siphash>)->DenseRange(0, seeds::range_gen_seeds.size()-1)->Iterations(100);
//BENCHMARK(BM_BFComparison_QueryOverlappingRange<bloom_filters::BLOCKED, hash_functions::Siphash, hash_functions::Siphash, hash_functions::Siphash>)->DenseRange(0, seeds::range_gen_seeds.size()-1)->Iterations(100);
//BENCHMARK(BM_BFComparison_QueryOverlappingRange<bloom_filters::BLOCKED_ONE_BUCKET, hash_functions::Siphash, hash_functions::Siphash, hash_functions::Siphash>)->DenseRange(0, seeds::range_gen_seeds.size()-1)->Iterations(100);
//
///**
// * Benchmarks the querying of a single non-overlapping data block
// */
//template<bloom_filters::BLOOMFILTER_TYPE BT,  hash_functions::hash_func_signature bfHf, hash_functions::hash_func_signature F1, hash_functions::hash_func_signature F2>
//void BM_BFComparison_QueryNonOverlappingRange(benchmark::State& state) {
//    // Generate query range
//    auto rg = range_generator::RangeGenerator<uint64_t>(0, ULONG_LONG_MAX-1, &seeds::range_gen_seeds[state.range(0)]);
//    rg.GenerateNRanges(1, 0);
//
//    // Create query manager
//    BF_EDS_NC::QueryManager qm(ULONG_LONG_MAX);
//    qm.SetBloomFilterSettings(4096, 6, bfHf);
//    qm.SetF1(F1);
//    qm.SetF2(F2);
//    qm.LoadKeys(seeds::keys_64_bit[state.range(0) % seeds::keys_64_bit.size()], seeds::keys_64_bit[(state.range(0)+1) % seeds::keys_64_bit.size()]);
//
//    // Create EBF and query token
//    auto EBF = qm.CreateEBF<BT>(10, rg.nonOverlappingRanges[0]);
//    auto queryToken = qm.CreateQueryToken<BT>(rg.R);
//    counters::GlobalCounter::GetInstance()->ResetCount("F2");
//
//    int falsePositiveCount = 0;
//    for (auto _ : state) {
//        // Perform query
//        if (qm.Query<BT>(queryToken, EBF, 10)) falsePositiveCount++;
//    }
//
//    state.counters["f2_invocations"] = (counters::GlobalCounter::GetInstance()->GetCount("F2"))/state.iterations();
//    state.counters["fpr"] = float(falsePositiveCount)/float(state.iterations());
//    counters::GlobalCounter::GetInstance()->ResetCount("F2");

//    for (int i = 0; i < 6; ++i) {
//        printf("bCount_%d, %3llu\n", i, counters::GlobalCounter::GetInstance()->GetCount(std::to_string(i)));
//    }
//}
//BENCHMARK(BM_BFComparison_QueryNonOverlappingRange<bloom_filters::BASIC, hash_functions::Siphash, hash_functions::Siphash, hash_functions::Siphash>)->DenseRange(0, seeds::range_gen_seeds.size()-1)->Iterations(100);
//BENCHMARK(BM_BFComparison_QueryNonOverlappingRange<bloom_filters::BLOCKED, hash_functions::Siphash, hash_functions::Siphash, hash_functions::Siphash>)->DenseRange(0, seeds::range_gen_seeds.size()-1)->Iterations(100);
//BENCHMARK(BM_BFComparison_QueryNonOverlappingRange<bloom_filters::BLOCKED_ONE_BUCKET, hash_functions::Siphash, hash_functions::Siphash, hash_functions::Siphash>)->DenseRange(0, seeds::range_gen_seeds.size()-1)->Iterations(100);

//template<bloom_filters::BLOOMFILTER_TYPE BT> void BM_BFComparison_CreateEBF(benchmark::State& state) {
//    // Generate query range
//    auto rg = range_generator::RangeGenerator<uint64_t>(0, ULONG_LONG_MAX-1, &rand_bf_comparison_seed);
//    rg.GenerateNRanges(1, 0);
//
//    counters::GlobalCounter::GetInstance()->ResetCount("F2");
//    // Create query manager
//    BF_EDS_NC::QueryManager<uint64_t, BT> qm(64, 12800, 5);
//    for (auto _ : state) {
//        benchmark::DoNotOptimize(qm.createEBFForDataBlock(10, rg.nonOverlappingRanges[0].min, rg.nonOverlappingRanges[0].max));
//    }
//
//    state.counters["f2_invocations"] = (counters::GlobalCounter::GetInstance()->GetCount("F2"))/state.iterations();
//    counters::GlobalCounter::GetInstance()->ResetCount("F2");
//}
//BENCHMARK(BM_BFComparison_CreateEBF<bloom_filters::BASIC>);
//BENCHMARK(BM_BFComparison_CreateEBF<bloom_filters::BLOCKED>);
//BENCHMARK(BM_BFComparison_CreateEBF<bloom_filters::BLOCKED_ONE_BUCKET>);
