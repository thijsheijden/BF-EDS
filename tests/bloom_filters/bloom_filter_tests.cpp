#include "vector"
#include "gtest/gtest.h"

#include "bloom_filter/bloom_filter.hpp"
#include "bloom_filter/blocked_bloom_filter.hpp"
#include "hash_functions/highwayhash.hpp"
#include "private/BF_EDS_NC_p.hpp"

TEST(BloomFilterSuite, InsertsAndChecksCorrectly) {
    // Construct bloom filter
    bloom_filters::BlockedBloomFilter bf(4096, 4, hash_functions::Highwayhash);
    auto k1 = BF_EDS_NC::generateKey(32);

    std::unique_ptr<uint8_t[]> IDBuff(new uint8_t[9]);
    uint8_t c = '@';
    IDBuff[0] = c;
    for (uint64_t i = 0; i < 100; ++i) {
        memcpy(&IDBuff[1], &i, 8);
        ASSERT_FALSE(bf.check(IDBuff.get(), 9, k1.k.get(), k1.len));
        bf.insert(IDBuff.get(), 9, k1.k.get(), k1.len);
        ASSERT_TRUE(bf.check(IDBuff.get(), 9, k1.k.get(), k1.len));
    }
}

TEST(BloomFilterSuite, BlockedBloomFilterInsertsAndChecksCorrectly) {
    // Construct bloom filter
    bloom_filters::BlockedBloomFilter bf(6400, 4, hash_functions::Highwayhash);
    auto k1 = BF_EDS_NC::generateKey(32);

    auto* IDBuff = new uint8_t[9]; // 1 byte for c and 8 bytes for i
    uint8_t c = '@';
    IDBuff[0] = c;
    for (uint64_t i = 0; i < 100; ++i) {
        memcpy(&IDBuff[1], &i, 8);
        ASSERT_FALSE(bf.check(IDBuff, 9, k1.k.get(), k1.len));
        bf.insert(IDBuff, 9, k1.k.get(), k1.len);
        ASSERT_TRUE(bf.check(IDBuff, 9, k1.k.get(), k1.len));
    }

    delete[] IDBuff;
}
