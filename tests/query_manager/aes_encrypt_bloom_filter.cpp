#include "gtest/gtest.h"

#include "query_manager.hpp"
#include "private/seeding/keys.hpp"
#include "bloom_filter/256_bit_blocked_bloom_filter.hpp"

// Return true if all elements in the vector are equal
static inline bool vector_all_equal_u32(uint32x4_t a, uint32x4_t b) {
    // Compare vectors element-wise
    uint32x4_t cmp = vceqq_u32(a, b);

    // Check if all elements are 0xFFFFFFFF (i.e., all equal)
    // vmovn narrows to uint16x4_t, then vreinterpret_u64 to get bitmask
    uint64x2_t pairwise = vreinterpretq_u64_u32(cmp);
    return (vgetq_lane_u64(pairwise, 0) == ~0ULL) &&
           (vgetq_lane_u64(pairwise, 1) == ~0ULL);
}

bool equal_uint32x4x2(uint32x4x2_t a, uint32x4x2_t b) {
    return vector_all_equal_u32(a.val[0], b.val[0]) &&
           vector_all_equal_u32(a.val[1], b.val[1]);
}

TEST(QueryManagerSuite, EncryptsBloomFilterWithAES) {
    // Generate 32 byte AES key
    auto aes_key = BF_EDS_NC::generateKey(32);
    auto aes_key_hex = BF_EDS_NC::exportKeyAsHex(aes_key);

    // Create query manager and load AES key
    uint64_t maxVal = ULLONG_MAX - 1;
    BF_EDS_NC::QueryManager qm(maxVal);
    qm.GenerateKeys(64).LoadAESKey(aes_key_hex);
    qm.SetBloomFilterSettings(2560, 8, hash_functions::Highwayhash);

    // Create EBF with encryption
    auto unencrypted_bf = qm.CreateEBF<bloom_filters::BLOCKED_PARQUET>(0, {0, 10}, BF_EDS_NC::NONE);
    auto encrypted_bf = qm.CreateEBF<bloom_filters::BLOCKED_PARQUET>(0, {0, 10}, BF_EDS_NC::AES);

    auto* unencrypted_pbf = reinterpret_cast<bloom_filters::BlockedBloomFilterParquet*>(unencrypted_bf.get());
    auto* encrypted_pbf = reinterpret_cast<bloom_filters::BlockedBloomFilterParquet*>(encrypted_bf.get());

    // The two bloom filter bitsets should be the same size, but not contain the same values
    ASSERT_EQ(unencrypted_pbf->blocks.size(), encrypted_pbf->blocks.size());
    for (int i = 0; i < encrypted_pbf->blocks.size(); i++) {
        ASSERT_FALSE(equal_uint32x4x2(encrypted_pbf->blocks[i], unencrypted_pbf->blocks[i])); // All blocks should be different
    }
}

TEST(QueryManagerSuite, DecryptsBloomFilterWithAES) {
    // Generate 32 byte AES key
    auto aes_key = BF_EDS_NC::generateKey(32);
    auto aes_key_hex = BF_EDS_NC::exportKeyAsHex(aes_key);

    // Create query manager and load AES key
    uint64_t maxVal = ULLONG_MAX - 1;
    BF_EDS_NC::QueryManager qm(maxVal);
    qm.GenerateKeys(64).LoadAESKey(aes_key_hex);
    qm.SetBloomFilterSettings(2560, 8, hash_functions::Highwayhash);

    // Create encrypted and unencrypted BF
    auto encrypted_bf = qm.CreateEBF<bloom_filters::BLOCKED_PARQUET>(0, {0, 10}, BF_EDS_NC::AES);
    auto unencrypted_bf = qm.CreateEBF<bloom_filters::BLOCKED_PARQUET>(0, {0, 10}, BF_EDS_NC::NONE);

    // Decrypt the encrypted BF
    qm.DecryptEncryptedBF<bloom_filters::BLOCKED_PARQUET>(aes_key, encrypted_bf);

    // Cast BF's to Parquet blocked bloom filter
    auto* unencrypted_pbf = reinterpret_cast<bloom_filters::BlockedBloomFilterParquet*>(unencrypted_bf.get());
    auto* encrypted_pbf = reinterpret_cast<bloom_filters::BlockedBloomFilterParquet*>(encrypted_bf.get());

    // Assert the decrypted and encrypted bloom filters are equal
    ASSERT_EQ(unencrypted_pbf->blocks.size(), encrypted_pbf->blocks.size());
    for (int i = 0; i < encrypted_pbf->blocks.size(); i++) {
        ASSERT_TRUE(equal_uint32x4x2(encrypted_pbf->blocks[i], unencrypted_pbf->blocks[i])); // All blocks should be equal
    }
}

TEST(QueryManagerSuite, QueryEncryptedDecryptedBloomFilter) {
    // Generate 32 byte AES key
    auto aes_key = BF_EDS_NC::generateKey(32);
    auto aes_key_hex = BF_EDS_NC::exportKeyAsHex(aes_key);

    // Create query manager and load AES key
    uint64_t maxVal = ULLONG_MAX - 1;
    BF_EDS_NC::QueryManager qm(maxVal);
    qm.GenerateKeys(64).LoadAESKey(aes_key_hex);
    qm.SetBloomFilterSettings(2560, 8, hash_functions::Highwayhash);

    // Create encrypted bf
    auto encrypted_bf = qm.CreateEBF<bloom_filters::BLOCKED_PARQUET>(0, {0, 10}, BF_EDS_NC::AES);

    // Decrypt the encrypted BF
    qm.DecryptEncryptedBF<bloom_filters::BLOCKED_PARQUET>(aes_key, encrypted_bf);

    // Assert the decrypted and encrypted bloom filters are equal
    for (uint64_t i = 0; i < 10; i++) {
        auto tok = qm.CreateQueryToken<bloom_filters::BLOCKED_PARQUET>({0, i});
        ASSERT_TRUE(qm.Query<bloom_filters::BLOCKED_PARQUET>(tok, encrypted_bf, 0, BF_EDS_NC::AES));
    }
    for (uint64_t i = 11; i < 20; i++) {
        auto tok = qm.CreateQueryToken<bloom_filters::BLOCKED_PARQUET>({i, i+1});
        auto f = qm.Query<bloom_filters::BLOCKED_PARQUET>(tok, encrypted_bf, 0, BF_EDS_NC::AES);
    }
}