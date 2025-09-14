#ifndef BF_EDS_NC_BLOCKED_BLOOM_FILTER_HPP
#define BF_EDS_NC_BLOCKED_BLOOM_FILTER_HPP

#include "bloom_filter.hpp"

// Inspired by https://github.com/save-buffer/bloomfilter_benchmarks/blob/master/bloom_filters.h
namespace bloom_filters {
    /**
     * BlockedBloomFilter is a specialized bloom filter which uses buckets to increase locality of insertions and queries.
     * In this case 64 bit length blocks are used to fit inside one word.
     */
    class BlockedBloomFilter : public BloomFilter {
    private:
        std::vector<uint64_t> bitset;

    private:
        uint64_t* getBlock(uint64_t h);
        uint64_t constructMask(std::unique_ptr<uint64_t[]>& hashes, int f, int t);

    public:
        int numBlocks;

        /**
         * Creates a new blocked bloom filter.
         *
         * @param m defines the length of the filter and should be divisible by 64
         */
        BlockedBloomFilter(int m, int k, hash_functions::hash_func_signature hf) : BloomFilter(m, k, hf) {
            this->numBlocks = m/64;
            this->bitset.resize(this->numBlocks);
        }

        virtual ~BlockedBloomFilter() = default;
    public:
        // Insert inserts the given key into the bloom filter
        void insert(uint8_t* key, size_t keyLen) override;
        void insert(uint8_t* key, size_t keyLen, uint8_t* k1, size_t k1Len) override;

        // Check checks whether the given key is part of the bloom filter set (probabilistic)
        bool check(uint8_t* key, size_t keyLen) override;
        bool check(uint8_t* key, size_t keyLen, uint8_t* k1, size_t k1Len) override;

        // Basic index getters and setters
        bool get(int idx) override;
        void set(int idx, bool val) override;
        uint64_t getBlockByIdx(int blockIdx);
        void setBlockByIdx(int blockIdx, uint64_t block);
    };
}

#endif //BF_EDS_NC_BLOCKED_BLOOM_FILTER_HPP
