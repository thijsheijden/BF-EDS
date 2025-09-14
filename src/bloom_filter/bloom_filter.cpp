#include "bloom_filter/bloom_filter.hpp"
#include "bloom_filter/blocked_bloom_filter.hpp"

namespace bloom_filters {
    void BasicBloomFilter::insert(uint8_t *key, size_t keyLen) {
        this->insert(key, keyLen, nullptr, 0);
    }

    void BasicBloomFilter::insert(uint8_t *key, size_t keyLen, uint8_t* k1, size_t k1Len) {
        // Hash value with each hash function, then insert into bitset at index 'hash % m'
        uint64_t index;
        std::unique_ptr<uint64_t[]> hashes(new uint64_t[k]);
        this->hf({key, keyLen, k, k1, k1Len}, hashes.get());
        for (int i = 0; i < k; ++i) {
            index = hashes[i] & (this->m-1);
            this->bitset[index] = true;
        }
    }

    bool BasicBloomFilter::check(uint8_t* key, size_t keyLen) {
       return this->check(key, keyLen, nullptr, 0);
    }

    bool BasicBloomFilter::check(uint8_t* key, size_t keyLen, uint8_t* k1, size_t k1Len) {
        uint64_t index;
        std::unique_ptr<uint64_t[]> hashes(new uint64_t[k]);
        this->hf({key, keyLen, k, k1, k1Len}, hashes.get());
        bool allSet = true;
        for (int i = 0; i < k; ++i) {
            index = hashes[i] & (this->m - 1);
            allSet &= this->bitset[index];
        }

        return allSet;
    }
}