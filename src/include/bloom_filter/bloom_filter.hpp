#ifndef BF_EDS_NC_BLOOM_FILTER_HPP
#define BF_EDS_NC_BLOOM_FILTER_HPP

#include "cstdint"
#include "exception"
#include "vector"
#include "iostream"
#include "unistd.h"
#include "BF_EDS_NC/include/hash_functions/hash_functions.hpp"
#include "BF_EDS_NC/include/hash_functions/highwayhash.hpp"

namespace bloom_filters {
    enum BLOOMFILTER_TYPE {
        BASIC,
        BLOCKED,
        BLOCKED_ONE_BUCKET,
        BLOCKED_PARQUET,
        SPLIT_BLOCK_NO_MULTIPLY_SHIFT
    };

    class BloomFilter {
    protected:
        int k; // Number of hash functions to use
        hash_functions::hash_func_signature hf = hash_functions::Highwayhash; // The hash function this bloom filter uses
    public:
        uint64_t m; // Length of the bloom filter

        BloomFilter(int m, int k, hash_functions::hash_func_signature hf) {
            this->m = m;
            this->k = k;
            this->hf = hf;
        }

        virtual ~BloomFilter() = default;

        // Insert inserts the given key into the bloom filter
        virtual void insert(uint8_t* key, size_t keyLen) = 0;
        virtual void insert(uint8_t* key, size_t keyLen, uint8_t* k1, size_t k1Len) = 0;

        // Check checks whether the given key is part of the bloom filter set (probabilistic)
        virtual bool check(uint8_t* key, size_t keyLen) = 0;
        virtual bool check(uint8_t* key, size_t keyLen, uint8_t* k1, size_t k1Len) = 0;

        // Basic index getters and setters
        virtual bool get(int idx) = 0;
        virtual void set(int idx, bool val) = 0;
    };

    /**
     * Initializes a bloom filter of the given type BT.
     * @tparam BT The type of bloom filter to initialize and return.
     */
    std::unique_ptr<BloomFilter> initializeBloomFilter(int m, int k, hash_functions::hash_func_signature hf, BLOOMFILTER_TYPE type);

    class BasicBloomFilter : public BloomFilter {
    private:
        std::vector<bool> bitset; // Data structure which holds m bits
    public:
        BasicBloomFilter(int m, int k, hash_functions::hash_func_signature hf) : BloomFilter(m, k, hf) {
            this->bitset = std::vector<bool>(m);
        }

        virtual ~BasicBloomFilter() = default;

        void insert(uint8_t* key, size_t keyLen) override;
        void insert(uint8_t* key, size_t keyLen, uint8_t* k1, size_t k1Len) override;

        bool check(uint8_t* key, size_t keyLen) override;
        bool check(uint8_t* key, size_t keyLen, uint8_t* k1, size_t k1Len) override;

        bool get(int idx) final {
            return this->bitset[idx];
        };
        void set(int idx, bool val) final {
            this->bitset[idx] = val;
        };
    };
}

#endif //BF_EDS_NC_BLOOM_FILTER_HPP
