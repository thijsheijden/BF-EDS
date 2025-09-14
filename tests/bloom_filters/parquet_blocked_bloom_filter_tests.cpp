#include "gtest/gtest.h"
#include "bloom_filter/256_bit_blocked_bloom_filter.hpp"
#include "private/BF_EDS_NC_p.hpp"

TEST(BloomFilterSuite, ParquetBlockedBloomFilter) {
    auto bf = bloom_filters::BlockedBloomFilterParquet(100, 0.5);
    auto k1 = BF_EDS_NC::generateKey(64);

    std::array<uint8_t, 4> buff{};
    for (uint32_t i = 0; i < 100; ++i) {
        memcpy(&buff[0], &i, 4);
        ASSERT_FALSE(bf.check(buff.data(), 4, k1.k.get(), k1.len));
        bf.insert(buff.data(), 4, k1.k.get(), k1.len);
        ASSERT_TRUE(bf.check(buff.data(), 4, k1.k.get(), k1.len));
    }
}