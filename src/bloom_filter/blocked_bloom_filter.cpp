#include "bloom_filter/blocked_bloom_filter.hpp"

namespace bloom_filters {
    /**
     * Gets block using the provided hash value. The last of the k+1 hash values should be used to determine which block the
     * rest of the values should be placed in.
     */
    uint64_t* BlockedBloomFilter::getBlock(uint64_t h) {
        return &this->bitset[h % this->numBlocks];
    }

    /**
     * Constructs a mask for the given value using the k provided hash results. Each hash result is used to determine a
     * bit within the word that will be set, and all these set bits together form the mask.
     *
     * @param hashes should be length k.
     */
    uint64_t BlockedBloomFilter::constructMask(std::unique_ptr<uint64_t[]>& hashes, int f, int t) {
        uint64_t mask = 0;
        for (int i = f; i < t; ++i) {
            mask |= 1ull << (hashes[i] & 63);
        }

        return mask;
    }

    void BlockedBloomFilter::insert(uint8_t *key, size_t keyLen) {
        this->insert(key, keyLen, nullptr, 0);
    }

    void BlockedBloomFilter::insert(uint8_t *key, size_t keyLen, uint8_t *k1, size_t k1Len) {
        std::unique_ptr<uint64_t[]> hashes(new uint64_t[k+2]); // k+1, use the additional hash to index the block (workaround as when querying == k is done to check for match
        this->hf({key, keyLen, this->k+2, k1, k1Len}, hashes.get());
        uint64_t* block = this->getBlock(hashes[k]); // Last hash
        uint64_t* block_2 = this->getBlock(hashes[k+1]); // Last hash
        *block |= this->constructMask(hashes, 0, (k/2));
        *block_2 |= this->constructMask(hashes, (k/2), k);
    }

    bool BlockedBloomFilter::check(uint8_t *key, size_t keyLen) {
        return this->check(key, keyLen, nullptr, 0);
    }

    bool BlockedBloomFilter::check(uint8_t *key, size_t keyLen, uint8_t *k1, size_t k1Len) {
        std::unique_ptr<uint64_t[]> hashes(new uint64_t[k+2]);
        this->hf({key, keyLen, this->k+2, k1, k1Len}, hashes.get());
        uint64_t* block = this->getBlock(hashes[k]);
        uint64_t* block_2 = this->getBlock(hashes[k+1]);
        uint64_t mask = this->constructMask(hashes, 0, k/2);
        uint64_t mask_2 = this->constructMask(hashes, (k/2), k);
        return ((*block & mask) == mask) && ((*block_2 & mask_2) == mask_2); // Use AND to check that all bits set in mask are also set in the block
    }

    bool BlockedBloomFilter::get(int idx) {
        // Bit index within the selected block, convert to mask with the bit at that index set
        uint64_t inBlockIdxMask = 1ull << (idx & 63);
        uint64_t b = idx/64;
        uint64_t block = this->bitset[b];
        return block & inBlockIdxMask;
    }

    void BlockedBloomFilter::set(int idx, bool val) {
        // Bit index within the selected block, convert to mask with the bit at that index set
        uint64_t bitUnsetMask = 1ull << (idx & 63);
        uint64_t bitSetMask = val ? 1ull << (idx & 63) : 0;
        uint64_t block = this->bitset[idx/64];

        // First clear the bit using AND with inverted mask, then set the bit using OR
        this->bitset[idx/64] = ((block & ~bitUnsetMask) | bitSetMask);
    }

    uint64_t BlockedBloomFilter::getBlockByIdx(int blockIdx) {
        return this->bitset[blockIdx];
    }

    void BlockedBloomFilter::setBlockByIdx(int blockIdx, uint64_t block) {
        this->bitset[blockIdx] = block;
    }
}