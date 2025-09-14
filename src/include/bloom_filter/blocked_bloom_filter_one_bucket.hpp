#ifndef BF_EDS_NC_BLOCKED_BLOOM_FILTER_ONE_BUCKET_HPP
#define BF_EDS_NC_BLOCKED_BLOOM_FILTER_ONE_BUCKET_HPP

#include "bloom_filter.hpp"
#include "private/global_counter.hpp"

// Inspired by https://github.com/save-buffer/bloomfilter_benchmarks/blob/master/bloom_filters.h
namespace bloom_filters {
    /**
     * BlockedBloomFilter is a specialized bloom filter which uses buckets to increase locality of insertions and queries.
     * In this case 64 bit length blocks are used to fit inside one word.
     */
    template<typename T = uint64_t> class BlockedBloomFilterOneBucket : public BloomFilter {
    private:
        std::vector<T> bitset;
        // The width of each block (in bits)
        int blockWidth = 64;

    private:
        /**
         * Gets block using the provided hash value. The last of the k+1 hash values should be used to determine which block the
         * rest of the values should be placed in.
         */
        T* getBlock(uint64_t h) {
            return &this->bitset[((h >> 32) * this->numBlocks) >> 32];
        }

        /**
         * Constructs a mask for the given value using the k provided hash results. Each hash result is used to determine a
         * bit within the word that will be set, and all these set bits together form the mask.
         *
         * @param hashes should be length k.
         */
        T constructMask(const std::vector<uint64_t>& hashes) {
            T mask = 0;
            for (int i = 0; i < k; ++i) {
//                counters::GlobalCounter::GetInstance()->IncrementCount(std::to_string(hashes[i] % blockWidth));
                mask |= (T)1 << (hashes[i] & (blockWidth-1));
            }

            return mask;
        }

    public:
        int numBlocks;

        /**
         * Creates a new blocked bloom filter.
         *
         * @param m defines the length of the filter and should be divisible by 64
         */
        BlockedBloomFilterOneBucket(int m, int k, hash_functions::hash_func_signature hf) : BloomFilter(m, k, hf) {
            this->blockWidth = (sizeof(T)*8);
            this->numBlocks = m/blockWidth;
            this->bitset.resize(this->numBlocks);
        }

        virtual ~BlockedBloomFilterOneBucket() = default;
    public:
        void insert(uint8_t *key, size_t keyLen) override {
            this->insert(key, keyLen, nullptr, 0);
        }

        void insert(uint8_t *key, size_t keyLen, uint8_t *k1, size_t k1Len) override {
            std::vector<uint64_t> hashes(k+1); // k+1, use the additional hash to index the block (workaround as when querying == k is done to check for match
            this->hf({key, keyLen, this->k+1, k1, k1Len}, hashes.data());
//            counters::GlobalCounter::GetInstance()->IncrementCount(std::to_string(hashes[k] % numBlocks));
            T* block = this->getBlock(hashes[k]); // Last hash
            *block |= this->constructMask(hashes);
        }

        bool check(uint8_t *key, size_t keyLen) override {
            return this->check(key, keyLen, nullptr, 0);
        }

        bool check(uint8_t *key, size_t keyLen, uint8_t *k1, size_t k1Len) override {
            std::vector<uint64_t> hashes(k+1);
            this->hf({key, keyLen, this->k+1, k1, k1Len}, hashes.data());
            T* block = this->getBlock(hashes[k]);
            T mask = this->constructMask(hashes);
            return ((*block & mask) == mask); // Use AND to check that all bits set in mask are also set in the block
        }

        bool get(int idx) override {
            // Bit index within the selected block, convert to mask with the bit at that index set
            T inBlockIdxMask = (T)1 << (idx & (blockWidth-1));
            T b = idx/blockWidth;
            T block = this->bitset[b];
            return block & inBlockIdxMask;
        }

        void set(int idx, bool val) override {
            // Bit index within the selected block, convert to mask with the bit at that index set
            T bitUnsetMask = (T)1 << (idx & (blockWidth-1));
            T bitSetMask = val ? (T)1 << (idx & (blockWidth-1)) : 0;
            T block = this->bitset[idx/blockWidth];

            // First clear the bit using AND with inverted mask, then set the bit using OR
            this->bitset[idx/blockWidth] = ((block & ~bitUnsetMask) | bitSetMask);
        }

        T getBlockByIdx(int blockIdx) {
            return this->bitset[blockIdx];
        }

        void setBlockByIdx(int blockIdx, T block) {
            this->bitset[blockIdx] = block;
        }
    };
}
#endif //BF_EDS_NC_BLOCKED_BLOOM_FILTER_ONE_BUCKET_HPP
