#ifndef BF_EDS_NC_QUERY_MANAGER_HPP
#define BF_EDS_NC_QUERY_MANAGER_HPP

#include "random"

#include "bloom_filter/bloom_filter.hpp"
#include "binary_interval_trees/binary_interval_trees.hpp"
#include "hash_functions/siphash.hpp"
#include "private/BF_EDS_NC_p.hpp"

namespace BF_EDS_NC {
    /**
     * BF_ENCRYPTION_METHOD defines the three methods a bloom filter can be encrypted.
     */
    enum BF_ENCRYPTION_METHOD {
        AES,
        XOR,
        NONE
    };

    /**
     * A Token consists of a vector of k-length vectors containing pairs of positions and kPos values (calculated using F1),
     * which can be used to determine whether a given value is present in an EBF. If all k pairs are in the EBF the value
     * is most likely present in the EBF.
     */
    struct Token {
        uint64_t block1Idx;
        uint64_t block2Idx;
        uint64_t hash;
        uint64_t k_pos;
        std::vector<std::pair<uint64_t, uint64_t>> elems; // Each token is <pos, kPos>
        std::vector<uint32_t> split_block_hashes; // The eight hashes created by the split block bloom filter
    };

    /**
     * A QueryToken can be used to query an EBF for a specific range of values.
     */
    struct QueryToken {
        std::string aes_key;
        std::vector<Token> tokens;
    };

    class QueryManager {
    private:
        // Keys used for F1 and F2. If AES256-CBC is used as bloom filter hash function, k1 is used as the AES key
        key k1, k2;

        // Key used for AES encryption of the bloom filter
        key aes_key;

        // The number of significant bits the tree uses. Should be large enough to fit the largest (expected) column value. For int64 and string this will be 64.
        size_t sBits = 64;

        // PRFs F1 and F2
        hash_functions::hash_func_signature F1 = hash_functions::Highwayhash;
        hash_functions::hash_func_signature F2 = hash_functions::Highwayhash;

        // Bloom filter settings
        int m = 4096;
        int k = 6;
        hash_functions::hash_func_signature bloomFilterHashFunction = hash_functions::Highwayhash;

    public:
        /**
         * Basic constructor. After calling the constructor, keys k1 and k2 should either be generated or loaded from hex strings.
         * @param maxRangeValue The largest value that will be queried.
         */
        QueryManager(uint64_t maxValue) {
            auto _sBits = ceil(log2(maxValue));
            this->sBits = _sBits >= 64 ? 64 : size_t(_sBits);
            this->GenerateKeys(64);
        }

    public:
        void SetF1(hash_functions::hash_func_signature _F1) {
            this->F1 = _F1;
        }

        void SetF2(hash_functions::hash_func_signature _F2) {
            this->F2 = _F2;
        }

        void SetBloomFilterSettings(int _m, int _k, hash_functions::hash_func_signature _bloomFilterHashFunction) {
            this->m = _m;
            this->k = _k;
            this->bloomFilterHashFunction = _bloomFilterHashFunction;
        }

    public:
        /**
         * Generates two new keys and sets these as k1 and k2
         */
         QueryManager& GenerateKeys(size_t numBytes);

         /**
          * Loads the given hex strings as k1 and k2
          */
          QueryManager& LoadKeys(std::string &_k1, std::string &_k2);

    private:
        /**
          * Arguments required to create a single token, which is part of the vectors of 'tokens' in the QueryToken struct
          * @param nodeID The ID of the node, part of the MCS, to be added to the token
          * @param nodeIDLen The length of the node ID
          * @param m, k Bloom filter bitset size (m) and hash function count (k)
          * @param k1, k2 The two keys used for F1 and F2
          * @param bloomFilterHashFunction, F1 The two PRFs to use for bloom filter indexing and for F1
          * @param shuffle Whether to add and shuffle tokens
          */
        template<bloom_filters::BLOOMFILTER_TYPE BT>
        Token createToken(uint8_t* nodeID, size_t nodeIDLen, bool shuffle);

    public:
        /**
         * Converts the given range to a uint64 range
         * @tparam T The type of the members of range r
         * @param r The range of type T to convert to a uint64 range
         */
        template<typename T>
        binary_interval_trees::range<uint64_t> MapRangeToUint64Range(binary_interval_trees::range<T> r);

        /**
         * Creates an Encrypted Bloom Filter of the given type BT for the given range
         * @tparam BT The type of bloom filter to use (Basic, Partitioned & Blocked, Blocked)
         * @param blockID ID of the data block/file/row group
         * @param blockRange Block data range
         * @param encryption_method The method of encrypting the bloom filter
         */
        template<bloom_filters::BLOOMFILTER_TYPE BT>
        std::unique_ptr<bloom_filters::BloomFilter> CreateEBF(uint64_t blockID, binary_interval_trees::range<uint64_t> blockRange, BF_ENCRYPTION_METHOD encryption_method = NONE);

        /**
         * Creates a query token for the given query range. Helper functions for converting string and int64 ranges
         * exist.
         * @param r The range that the query token should query for
         * @param shuffle Whether to shuffle the query token elements (adds randomness but makes benchmarks more unpredictable)
         */
        template<bloom_filters::BLOOMFILTER_TYPE BT>
        QueryToken CreateQueryToken(binary_interval_trees::range<uint64_t> r, bool shuffle = true) {
            QueryToken Tok;
            if (this->aes_key.k) {
                Tok.aes_key = exportKeyAsHex(this->aes_key);
            }

            // Determine tree max based on significant bit count
            uint64_t treeMax = 0;
            this->sBits == 64 ? treeMax = ULLONG_MAX-1 : treeMax = ((uint64_t)1 << this->sBits)-1;

            // Generate MCS for range (0, b) and (a, T)
            auto MCS1b = binary_interval_trees::calculateMinimumCoverageSetForRange({0, r.max}, this->sBits);
            auto MCSAT = binary_interval_trees::calculateMinimumCoverageSetForRange({r.min, treeMax}, this->sBits);

            // Create buffer space
            size_t IDBuffSize = 1+16+k1.len; // 1 byte for symbol, 16 bytes for the max ID and x bytes for the key [symbol, node_id, k1]
            std::unique_ptr<uint8_t[]> IDBuff(new uint8_t[IDBuffSize]);
            memcpy(&IDBuff[17], k1.k.get(), k1.len); // Leave indices 1-16 for node ID

            // Prepend and add IDs to vector
            uint8_t cMin = '*';
            uint8_t cMax = '@';
            IDBuff[0] = cMin;
            for (const __uint128_t e : MCS1b) {
                memcpy(&IDBuff[1], &e, 16);
                Tok.tokens.push_back(this->createToken<BT>(
                    IDBuff.get(), IDBuffSize,
                    shuffle));
            }

            IDBuff[0] = cMax;
            for (const __uint128_t e : MCSAT) {
                memcpy(&IDBuff[1], &e, 16);
                Tok.tokens.push_back(this->createToken<BT>(
                    IDBuff.get(), IDBuffSize,
                    shuffle));
            }

            // TODO: Use a set seed so randomly generated elements are the same between runs
            std::random_device rd;
            auto gen = std::mt19937_64(rd());  // 64-bit Mersenne Twister RNG

            // Add random elements to the query token, up to size 2*log2(T-1)
            uint64_t lambda_U = (2*sBits);
            if (lambda_U > Tok.tokens.size()) {
                uint64_t randToksToAdd = lambda_U - Tok.tokens.size(); // log2(T-1) can be simplified to just sBits

                std::uniform_int_distribution<uint64_t> d(0, ULLONG_MAX);
                for (int i = 0; i < randToksToAdd; ++i) {
                    auto v1 = d(gen);
                    auto v2 = d(gen);
                    memcpy(&IDBuff[1], &v1, 8);
                    memcpy(&IDBuff[9], &v2, 8);
                    Tok.tokens.push_back(this->createToken<BT>(
                            IDBuff.get(), IDBuffSize,
                            shuffle));
                }
            }

            if (shuffle) {
                auto rng = std::default_random_engine { rd() };
                std::shuffle(std::begin(Tok.tokens), std::end(Tok.tokens), rng);
            }

            return Tok;
        }

        /**
         * Queries the given EBF using the given query token. Returns true if EBF contains the query range
         * @tparam BT The type of bloom filter EBF is
         * @param qToken The query token
         * @param EBF The encrypted bloom filter that will be queried
         * @param blockID The ID of the data block
          * @param encryption_method The method with which the bloom filter was encrypted
         */
        template<bloom_filters::BLOOMFILTER_TYPE BT>
        bool Query(const QueryToken& qToken, std::unique_ptr<bloom_filters::BloomFilter>& EBF, uint64_t blockID, BF_ENCRYPTION_METHOD encryption_method = NONE);

    public:
        /**
         * Loads the given key as AES key (must be 32 bytes)
         */
        QueryManager& LoadAESKey(std::string &_k);

        /**
         * Decrypts the given bloom filter using the given AES key. This key has to be provided as the server won't store
         * the AES decryption key, but this key will be provided in the query token.
         */
        template<bloom_filters::BLOOMFILTER_TYPE BT>
        void DecryptEncryptedBF(key& aes_key_, std::unique_ptr<bloom_filters::BloomFilter>& encrypted_bf) {
            std::cout << "REACH inside QM!" << std::endl;
        }

        template<>
        void DecryptEncryptedBF<bloom_filters::BLOCKED_PARQUET>(key& aes_key_, std::unique_ptr<bloom_filters::BloomFilter>& encrypted_bf);

        template<>
        void DecryptEncryptedBF<bloom_filters::SPLIT_BLOCK_NO_MULTIPLY_SHIFT>(key& aes_key_, std::unique_ptr<bloom_filters::BloomFilter>& encrypted_bf);
    };

    /**
     * maps the given string to an unsigned integer
     * @param s The string to map
     * @param m The maximum length of the string to be taken into account
     * @param b The exponent base (determines the decrease in weight per character, higher = more weight assigned to early characters in the string)
     *
     * The parameters m and b need to be balanced to prevent overflowing the integer value, which will destroy the accuracy.
     */
    uint64_t mapStringToUint64(std::string s, uint32_t m = 11, double b = 32);
}

#endif //BF_EDS_NC_QUERY_MANAGER_HPP
