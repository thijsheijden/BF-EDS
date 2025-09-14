//#include "BF_EDS_NC.hpp"
//#include "benchmark/benchmark.h"
//#include "private/range_generator.h"
//#include "hash_functions/hash_functions.hpp"
//#include "hash_functions/highwayhash.hpp"
//#include "hash_functions/SHA256.hpp"
//
//// Range from m: 256 and k: 2 to m: 65000 and k: 16
//template <hash_functions::hash_func_signature bfHf, hash_functions::hash_func_signature H1, hash_functions::hash_func_signature H2>
//void BM_Lib_BloomFilterFalsePositiveRate(benchmark::State& state) {
//    // Generate random range and x random ranges which might overlap
//    int testCases = 1000;
//    auto rg = range_generator::RangeGenerator<uint64_t>(0, ULONG_LONG_MAX-1);
//    rg.GenerateNRanges(testCases, 0.5);
//
//    // Create query manager
//    BF_EDS_NC::QueryManager<uint64_t> qm(64, state.range(0), state.range(1), bfHf, H1, H2);
//    qm.generateKeys(64);
//
//    // Create EBF
//    auto EBF = qm.createEBFForDataBlock(10, rg.R.min, rg.R.max);
//
//    for (auto _ : state) {
//        float falsePositiveCount = 0;
//        for (auto r : rg.overlappingRanges) {
//            BF_EDS_NC::QueryToken Tok = qm.generateQueryToken(r.min, r.max);
//            bool qOverlaps = qm.query(Tok, EBF, 10);
//            if (!qOverlaps) {
//                exit(-1); // Should not happen
//            }
//        }
//        for (auto r : rg.nonOverlappingRanges) {
//            BF_EDS_NC::QueryToken Tok = qm.generateQueryToken(r.min, r.max);
//            bool qOverlaps = qm.query(Tok, EBF, 10);
//            if (qOverlaps) falsePositiveCount++;
//        }
//
//        state.counters["false_positive_ratio"] = falsePositiveCount / float(rg.nonOverlappingRanges.size());
//    }
//}
//// Using Murmur3 as bloom filter hash func
//BENCHMARK_TEMPLATE(BM_Lib_BloomFilterFalsePositiveRate, hash_functions::Highwayhash, hash_functions::Highwayhash, hash_functions::Highwayhash)->Ranges({{256, 1 << 13}, {2, 16}});