#include <private/seeding/range_generator_seeds.hpp>

#include "gtest/gtest.h"

#include "query_manager.hpp"
#include "private/range_generator.h"
#include "BF_EDS_NC/include/private/seeding/keys.hpp"

template<bloom_filters::BLOOMFILTER_TYPE BT>
void correctlyQueriesBloomFilterType(int m, int k, BF_EDS_NC::BF_ENCRYPTION_METHOD encryption_method = BF_EDS_NC::NONE) {
    double total_false_positive_rate = 0;
    double iterations = 100;
    for (int i = 0; i < iterations; i++) {
        for (uint64_t bits = 4; bits < 65; ++bits) {
            // Create query manager
            uint64_t maxVal = bits < 64 ? 1ull << bits : ULLONG_MAX - 1;
            BF_EDS_NC::QueryManager qm(maxVal);
            qm.GenerateKeys(64).LoadAESKey(seeds::keys_32_bit[0]);
            qm.SetBloomFilterSettings(m, k, hash_functions::Highwayhash64);
            qm.SetF1(hash_functions::Highwayhash64);
            qm.SetF2(hash_functions::Highwayhash64);

            // Generate range tests
            uint64_t ma = ((uint64_t) 1 << bits) - 1;
            if (bits == 64) ma = ULLONG_MAX - 1;
            int64_t seed = seeds::range_gen_seeds[i];
            auto rg = range_generator::RangeGenerator<uint64_t>(0, ma, &seed);
            rg.GenerateNRanges(100, 0.5);

            // Create EBF for this range
            auto EBF = qm.CreateEBF<BT>(10, rg.R, encryption_method);

            // If using AES, decrypt the BF before querying
            if (encryption_method == BF_EDS_NC::AES) {
                BF_EDS_NC::key aes_key = BF_EDS_NC::hexStringToKey(seeds::keys_32_bit[0]);
                qm.DecryptEncryptedBF<BT>(aes_key, EBF);
            }

            for (auto t: rg.overlappingRanges) {
                auto tok = qm.CreateQueryToken<BT>(t);
                bool qOverlaps = qm.Query<BT>(tok, EBF, 10, encryption_method);
                if (!qOverlaps) {
                    FAIL();
                }
            }

            double falsePositiveCount = 0;
            for (auto t: rg.nonOverlappingRanges) {
                auto tok = qm.CreateQueryToken<BT>(t);
                if (qm.Query<BT>(tok, EBF, 10, encryption_method)) falsePositiveCount++;
            }

            double falsePositiveRatio =
                    falsePositiveCount > 0 ? falsePositiveCount / static_cast<double>(rg.nonOverlappingRanges.size()) : 0;
            total_false_positive_rate += falsePositiveRatio / iterations;
        }
    }

    fprintf(stdout, "Finished running testcases with encryption method %u, false positive rate: %3f\n", encryption_method, total_false_positive_rate);
    fflush(stdout);
}

TEST(QueryManagerSuite, CorrectlyQueriesAllBloomFilterTypes) {
    // correctlyQueriesBloomFilterType<bloom_filters::BASIC>(8192, 6, BF_EDS_NC::NONE);
    // correctlyQueriesBloomFilterType<bloom_filters::BASIC>(8192, 8, BF_EDS_NC::XOR);
    // correctlyQueriesBloomFilterType<bloom_filters::BLOCKED_ONE_BUCKET>(64000, 6, BF_EDS_NC::NONE);
    // correctlyQueriesBloomFilterType<bloom_filters::BLOCKED_ONE_BUCKET>(32768, 8, BF_EDS_NC::XOR);
    // correctlyQueriesBloomFilterType<bloom_filters::SPLIT_BLOCK_NO_MULTIPLY_SHIFT>(8192, 8, BF_EDS_NC::NONE);
    // correctlyQueriesBloomFilterType<bloom_filters::SPLIT_BLOCK_NO_MULTIPLY_SHIFT>(8192, 8, BF_EDS_NC::AES);
    // correctlyQueriesBloomFilterType<bloom_filters::BLOCKED_PARQUET>(8192, 8, BF_EDS_NC::AES);
    correctlyQueriesBloomFilterType<bloom_filters::BLOCKED_PARQUET>(8192, 8, BF_EDS_NC::NONE);
    // correctlyQueriesBloomFilterType<bloom_filters::BLOCKED_PARQUET>(8192, 8, BF_EDS_NC::XOR);
}