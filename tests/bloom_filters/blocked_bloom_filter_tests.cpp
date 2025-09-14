#include "gtest/gtest.h"
#include "bloom_filter/bloom_filter.hpp"
#include "hash_functions/highwayhash.hpp"
#include "hash_functions/siphash.hpp"
#include "hash_functions/Blake3.hpp"

TEST(BlockedBloomFilterSuite, GetsCorrectly) {
    bloom_filters::BasicBloomFilter bf(2048, 1, hash_functions::Siphash);

    for (int i = 0; i < bf.m; ++i) {
        ASSERT_FALSE(bf.get(i));
        bf.set(i, true);
        ASSERT_TRUE(bf.get(i));
    }
}

TEST(BlockedBloomFilterSuite, SetsCorrectly) {
    bloom_filters::BasicBloomFilter bf(4096, 5, hash_functions::Siphash);

    for (int i = 0; i < 64; ++i) {
        bf.set(i, true);
    }
    bf.set(32, false);
    for (int i = 0; i < 31; ++i) {
        ASSERT_TRUE(bf.get(i));
    }
    ASSERT_FALSE(bf.get(32));
    for (int i = 33; i < 64; ++i) {
        ASSERT_TRUE(bf.get(i));
    }
}

//TEST(BlockedBloomFilterSuite, InsertsAndChecksCorrectly) {
//    bloom_filters::BlockedBloomFilterOneBucket<uint32_t> bf(2112, 4, bloom_filters::hash_functions::SHA256_EVP);
//
//    std::unique_ptr<uint8_t[]> keyBuff(new uint8_t[4]);
//    for (uint32_t i = 1; i < 32; ++i) {
//        memcpy(&keyBuff[0], &i, 4);
//        ASSERT_FALSE(bf.check(keyBuff.get(), 4));
//        bf.insert(keyBuff.get(), 4);
//        ASSERT_TRUE(bf.check(keyBuff.get(), 4));
//    }
//}