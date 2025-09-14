#pragma once

#include "BF_EDS_NC/include/bloom_filter/bloom_filter.hpp"
#include "BF_EDS_NC/include/private/sse2neon.hpp"
#include "BF_EDS_NC/include/hash_functions/highwayhash.hpp"

namespace bloom_filters {
    class SplitBlockBloomFilterNoMultiplyShiftHash : public BloomFilter {
    public:
        // Bitset which consists of blocks of 256 bits, each block consists of 4 vectors of each 2 uint32_t values
        std::vector<uint32x4x2_t> blocks;
        int numBlocks;
    public:
        SplitBlockBloomFilterNoMultiplyShiftHash(int m) : BloomFilter(m, 8, nullptr){
            this->numBlocks = m/256;
            this->blocks.resize(this->numBlocks);
        }

        uint32x4x2_t* getBlock(uint32_t hash) {
            return &this->blocks[((uint64_t)hash * this->numBlocks) >> 32];
        }

        uint32x4x2_t constructMask(uint32x4x2_t hashes) {
            // Constants used in multiply-shift hashing (same as in Parquet)
            const uint32_t rehash_vals[8] ={0x47b6137bU, 0x44974d91U, 0x8824ad5bU, 0xa2b7289dU,
                                            0x705495c7U, 0x2df1424bU, 0x9efc4947U, 0x5c6bfb31U};

            // Load rehash constants into two 128-bit vectors
            uint32x4x2_t rehash;
            rehash.val[0] = vld1q_u32(&rehash_vals[0]); // first 4 constants
            rehash.val[1] = vld1q_u32(&rehash_vals[4]); // next 4 constants

            /* Multiply and shift: (rehash * hash) >> 27
             * (shifting right by 27 leaves only 5 bits, being within a range [0, 31])
             */
            uint32x4x2_t shift;
            shift.val[0] = vshrq_n_u32(vmulq_u32(rehash.val[0], hashes.val[0]), 27);
            shift.val[1] = vshrq_n_u32(vmulq_u32(rehash.val[1], hashes.val[1]), 27);

            // Create "1" in all lanes for left-shifting
            uint32x4_t ones = vdupq_n_u32(1);

            // Shift left by the per-lane shift values (must reinterpret to signed for vshl)
            uint32x4x2_t result;
            result.val[0] = vshlq_u32(ones, vreinterpretq_s32_u32(shift.val[0]));
            result.val[1] = vshlq_u32(ones, vreinterpretq_s32_u32(shift.val[1]));

            return result;
        }
    public:
        void insert(uint8_t *key, size_t keyLen) override {
            this->insert(key, keyLen, nullptr, 0);
        }

        void insert(uint8_t *key, size_t keyLen, uint8_t *k1, size_t k1Len) override;

        bool check(uint8_t *key, size_t keyLen) override {
            return this->check(key, keyLen, nullptr, 0);
        }

        bool check(uint8_t *key, size_t keyLen, uint8_t *k1, size_t k1Len) override;

        bool get(int idx) override {

        }

        void set(int idx, bool val) override {

        }

        /**
         * Gets the 256 bit block at the given index
         */
        uint32x4x2_t* GetBlockByIdx(int blockIdx) {
            return &this->blocks[blockIdx];
        }

        void SetBlockByIdx(int blockIdx, uint32x4x2_t block) {

        }
    };
}