#include "gtest/gtest.h"

#include "query_manager.hpp"
#include "private/seeding/keys.hpp"
#include "bloom_filter/256_bit_blocked_bloom_filter.hpp"

TEST(ParquetBloomFilterSuite, EncryptsAndQueriesUsingXOR) {
    // Create query manager and load AES key
    uint64_t maxVal = ULLONG_MAX - 1;
    BF_EDS_NC::QueryManager qm(maxVal);
    qm.GenerateKeys(64);
    qm.SetBloomFilterSettings(2560, 8, hash_functions::Highwayhash);

    // Create encrypted bf
    auto encrypted_bf = qm.CreateEBF<bloom_filters::BLOCKED_PARQUET>(0, {0, 10}, BF_EDS_NC::XOR);

    for (uint64_t i = 0; i < 10; i++) {
        auto tok = qm.CreateQueryToken<bloom_filters::BLOCKED_PARQUET>({0, i});
        ASSERT_TRUE(qm.Query<bloom_filters::BLOCKED_PARQUET>(tok, encrypted_bf, 0, BF_EDS_NC::XOR));
    }
    for (uint64_t i = 11; i < 20; i++) {
        auto tok = qm.CreateQueryToken<bloom_filters::BLOCKED_PARQUET>({i, i+1});
        auto f = qm.Query<bloom_filters::BLOCKED_PARQUET>(tok, encrypted_bf, 0, BF_EDS_NC::XOR);
    }
}