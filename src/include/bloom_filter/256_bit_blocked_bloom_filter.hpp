/**
 * Based on https://arxiv.org/pdf/2101.01719
 * This is the bloom filter Parquet uses under the hood.
 */

#ifndef BF_EDS_NC_256_BIT_BLOCKED_BLOOM_FILTER_HPP
#define BF_EDS_NC_256_BIT_BLOCKED_BLOOM_FILTER_HPP

#include "BF_EDS_NC/include/bloom_filter/bloom_filter.hpp"
#include "BF_EDS_NC/include/private/sse2neon.hpp"
#include "BF_EDS_NC/include/hash_functions/highwayhash.hpp"

namespace bloom_filters {
    class BlockedBloomFilterParquet : public BloomFilter {
    public:
        // Bitset which consists of blocks of 256 bits, each block consists of 4 vectors of each 2 uint32_t values
        std::vector<uint32x4x2_t> blocks;
        int numBlocks;
    public:
        static double libfilter_block_fpp_detail(double ndv, double bytes, double word_bits,
                                          double bucket_words, double hash_bits) {
            // From equation 3 of Putze et al.
            //
            // m = bytes * CHAR_BIT
            // n = ndv
            // c = m / n
            // b = m / (bucket_words * word_bits)
            // B = n * c / b = n * (m / n) / (m / (bucket_words * word_bits)) = m / (m /
            // (bucket_words * word_bits)) = bucket_words * word_bits k = number of hashes, in our
            // case bucket_words
            if (ndv == 0) return 0.0;
            if (bytes <= 0) return 1.0;
            if (ndv / (bytes * CHAR_BIT) > 3) return 1.0;

            double result = 0;
            const double lam =
                    bucket_words * (double)word_bits / (((double)bytes * CHAR_BIT) / (double)ndv);
            const double loglam = log(lam);
            const double log1collide = -hash_bits * log(2.0);
            const uint64_t MAX_J = 10000;
            for (uint64_t j = 0; j < MAX_J; ++j) {
                uint64_t i = MAX_J - 1 - j;
                double logp = i * loglam - lam - lgamma(i + 1);
                const double logfinner = bucket_words * log(1.0 - pow(1.0 - 1.0 / word_bits, i));
                const double logcollide = log(i) + log1collide;
                result += exp(logp + logfinner) + exp(logp + logcollide);
            }
            return (result > 1.0) ? 1.0 : result;
        }

        static uint64_t libfilter_block_bytes_needed_detail(double ndv, double fpp, double word_bits,
                                                     double bucket_words, double hash_bits) {
            const uint64_t bucket_bytes = (word_bits * bucket_words) / CHAR_BIT;
            uint64_t result = 1;
            while (libfilter_block_fpp_detail(ndv, result, word_bits, bucket_words, hash_bits) > fpp) {
                if (result * 2 < result) return result;
                result *= 2;
            }
            if (result <= bucket_bytes) return bucket_bytes;
            uint64_t lo = 0;
            while (lo + 1 < result) {
                // fprintf(stderr, "%d %d\n", (int)lo, (int)result);
                const uint64_t mid = lo + (result - lo) / 2;
                const double test = libfilter_block_fpp_detail(ndv, mid, word_bits, bucket_words, hash_bits);
                if (test < fpp)
                    result = mid;
                else if (test == fpp)
                    return ((mid + bucket_bytes - 1) / bucket_bytes) * bucket_bytes;
                else
                    lo = mid;
            }
            return ((result + bucket_bytes - 1) / bucket_bytes) * bucket_bytes;
        }
    public:
        /**
         * Constructor for Parquet based blocked bloom filter
         *
         * @param expectedNumInserts Expected number of elements to be inserted into the filter
         * @param fpr The wished-for false positive rate
         * @param hf The hash function the filter uses
         */
        BlockedBloomFilterParquet(uint64_t expectedNumInserts, float fpr) : BloomFilter(0, 8, nullptr) {
            this->numBlocks = libfilter_block_bytes_needed_detail(expectedNumInserts, fpr, 32, 8, 32);
            this->blocks.resize(numBlocks);
        }

        BlockedBloomFilterParquet(int m) : BloomFilter(m, 8, nullptr){
            this->numBlocks = m/256;
            this->blocks.resize(this->numBlocks);
        }

        uint32x4x2_t* getBlock(uint64_t hash) {
            /* Grab most significant 32 bits and use multiply shift
             * trick to skip having to perform a modulo operation
             */
            return &this->blocks[((hash >> 32) * this->numBlocks) >> 32];
        }

        /* Construct mask from the least significant 32 bits of the hash
         * using multiply shift hashing
         */
        uint32x4x2_t constructMask(uint32_t hash) {
            // Constants used in multiply-shift hashing (same as in Parquet)
            const uint32_t rehash_vals[8] ={0x47b6137bU, 0x44974d91U, 0x8824ad5bU, 0xa2b7289dU,
                                            0x705495c7U, 0x2df1424bU, 0x9efc4947U, 0x5c6bfb31U};

            // Load rehash constants into two 128-bit vectors
            uint32x4x2_t rehash;
            rehash.val[0] = vld1q_u32(&rehash_vals[0]); // first 4 constants
            rehash.val[1] = vld1q_u32(&rehash_vals[4]); // next 4 constants

            /* Broadcast hash across two 128-bit vectors
             * (set all uint32_t values to the 'hash' value)
             */
            uint32x4_t hash_vec = vdupq_n_u32(hash);

            /* Multiply and shift: (rehash * hash) >> 27
             * (shifting right by 27 leaves only 5 bits, being within a range [0, 31])
             */
            uint32x4x2_t shift;
            shift.val[0] = vshrq_n_u32(vmulq_u32(rehash.val[0], hash_vec), 27);
            shift.val[1] = vshrq_n_u32(vmulq_u32(rehash.val[1], hash_vec), 27);

            // Create 128 bit vector with value of 1 in all lanes
            uint32x4_t ones = vdupq_n_u32(1);

            /* Shift left by the per-lane shift values, reinterpret the shift values
             * as signed as the vshl left shift requires a positive signed value and
             * will otherwise shift to the right
             */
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

#endif //BF_EDS_NC_256_BIT_BLOCKED_BLOOM_FILTER_HPP
