/**
* This file contains methods related to generating query tokens for various types of bloom filters
*/

#include "query_manager.hpp"
#include "bloom_filter/256_bit_blocked_bloom_filter.hpp"

namespace BF_EDS_NC {
    template<>
    Token QueryManager::createToken<bloom_filters::BASIC>(uint8_t* nodeID, const size_t nodeIDLen, bool shuffle) {
        // Init search token for this ID
        Token tok;

        // Allocate buffers
        size_t F1InputBuffSize = 8+k2.len;
        std::vector<uint8_t> F1InputBuff(F1InputBuffSize); // [pos/index, k2]
        memcpy(&F1InputBuff[8], k2.k.get(), k2.len); // Copy k2 into indices 8->23

        std::vector<uint64_t> hashes(k);
        std::vector<uint64_t> F1ResHash(1);
        uint64_t index;

        // Hash ID k times (same k as bloom filters use)
        bloomFilterHashFunction({nodeID, nodeIDLen, k, k1.k.get(), k1.len}, hashes.data());
        for (int i = 0; i < k; ++i) {
            index = hashes[i] % m;
            memcpy(&F1InputBuff[0], &index, 8);
            F1({F1InputBuff.data(), F1InputBuffSize, 1, k1.k.get(), k1.len}, F1ResHash.data());

            // Add to token list
            tok.elems.emplace_back(index, F1ResHash[0]);
        }

        if (shuffle) std::shuffle(std::begin(tok.elems), std::end(tok.elems), std::default_random_engine{std::random_device()()});

        return tok;
    }

    template<>
    Token QueryManager::createToken<bloom_filters::BLOCKED>(uint8_t* nodeID, const size_t nodeIDLen, bool shuffle) {
        // Init search token for this ID
        Token tok;
        uint64_t numBlocks = m / 64; // TODO: Make this more resilient

        // Allocate buffers
        size_t F1InputBuffSize = 8+k2.len;
        std::unique_ptr<uint8_t[]> F1InputBuff(new uint8_t[F1InputBuffSize]); // [pos/index, k2]
        memcpy(&F1InputBuff[8], k2.k.get(), k2.len); // Copy k2 into indices 8->23

        std::unique_ptr<uint64_t[]> hashes(new uint64_t[k+2]); // One additional hash for the block index
        std::unique_ptr<uint64_t> F1ResHash(new uint64_t);
        uint64_t index;

        // Hash ID k times (same k as bloom filters use)
        bloomFilterHashFunction({nodeID, nodeIDLen, k+2, k1.k.get(), k1.len}, hashes.get());
        tok.block1Idx = hashes[k] % numBlocks;
        for (int i = 0; i < (k/2); ++i) {
            index = (tok.block1Idx*64) + (hashes[i] % 64); // Index within the block
            memcpy(&F1InputBuff[0], &tok.block1Idx, 8);
            F1({F1InputBuff.get(), F1InputBuffSize, 1, k1.k.get(), k1.len}, F1ResHash.get());

            // Add to token list
            tok.elems.emplace_back(index, *F1ResHash);
        }

        tok.block2Idx = hashes[k+1] % numBlocks;
        for (int i = (k/2); i < k; ++i) {
            index = (tok.block2Idx*64) + (hashes[i] % 64); // Index within the block
            memcpy(&F1InputBuff[0], &tok.block2Idx, 8);
            F1({F1InputBuff.get(), F1InputBuffSize, 1, k1.k.get(), k1.len}, F1ResHash.get());

            // Add to token list
            tok.elems.emplace_back(index, *F1ResHash);
        }

        // FIXME: This breaks this implementation
//        std::shuffle(std::begin(tok.elems), std::end(tok.elems), std::default_random_engine{std::random_device()()});

        return tok;
    }

    template<>
    Token QueryManager::createToken<bloom_filters::BLOCKED_ONE_BUCKET>(uint8_t* nodeID, const size_t nodeIDLen, bool shuffle) {
        // Init search token for this ID
        Token tok;
        uint64_t numBlocks = m / 64;

        // Allocate buffers
        size_t F1InputBuffSize = 8+k2.len;
        std::unique_ptr<uint8_t[]> F1InputBuff(new uint8_t[F1InputBuffSize]); // [pos/index, k2]
        memcpy(&F1InputBuff[8], k2.k.get(), k2.len); // Copy k2 into indices 8->23

        std::unique_ptr<uint64_t[]> hashes(new uint64_t[k+1]); // One additional hash for the block index
        std::unique_ptr<uint64_t> F1ResHash(new uint64_t);
        uint64_t index;

        // Hash ID k times (same k as bloom filters use)
        bloomFilterHashFunction({nodeID, nodeIDLen, k+1, k1.k.get(), k1.len}, hashes.get());
        tok.block1Idx = ((hashes[k] >> 32) * numBlocks) >> 32;
//        counters::GlobalCounter::GetInstance()->IncrementCount(std::to_string(hashes[k] % numBlocks));
        for (int i = 0; i < k; ++i) {
            index = hashes[i] & (64-1); // Index within the block
            memcpy(&F1InputBuff[0], &tok.block1Idx, 8);
            F1({F1InputBuff.get(), F1InputBuffSize, 1, k1.k.get(), k1.len}, F1ResHash.get());

            // Add to token list
            tok.elems.emplace_back(index, *F1ResHash);
        }

        if (shuffle) std::shuffle(std::begin(tok.elems), std::end(tok.elems), std::default_random_engine{std::random_device()()});

        return tok;
    }

    template<>
    Token QueryManager::createToken<bloom_filters::BLOCKED_PARQUET>(uint8_t* nodeID, const size_t nodeIDLen, bool shuffle) {
        // Init search token for this ID
        Token tok;
        tok.hash = hash_functions::Highwayhash256({nodeID, nodeIDLen, 1, this->k1.k.get(), this->k1.len});
        uint64_t numBlocks = m / 256;

        // Allocate buffers
        size_t F1InputBuffSize = 8+k2.len;
        std::unique_ptr<uint8_t[]> F1InputBuff(new uint8_t[F1InputBuffSize]); // [pos/index, k2]
        memcpy(&F1InputBuff[8], k2.k.get(), k2.len); // Copy k2 into indices 8->23

        uint64_t F1ResHash[4];
        tok.block1Idx = ((tok.hash >> 32) * numBlocks) >> 32;
        memcpy(&F1InputBuff[0], &tok.block1Idx, 8);
        F1({F1InputBuff.get(), F1InputBuffSize, 1, k1.k.get(), k1.len}, &F1ResHash[0]);
        tok.k_pos = F1ResHash[0];

        return tok;
    }

    template<>
    Token QueryManager::createToken<bloom_filters::SPLIT_BLOCK_NO_MULTIPLY_SHIFT>(uint8_t* nodeID, const size_t nodeIDLen, bool shuffle) {
        // Init query token for this ID
        Token tok;
        tok.split_block_hashes.resize(8); // Reserve capacity for the eight uint32_t values

        // Calculate hashes for the node ID
        uint32x4x2_t hashes;
        hash_functions::Highwayhash({nodeID, nodeIDLen, 1, this->k1.k.get(), this->k1.len}, reinterpret_cast<uint64_t*>(&hashes));

        // Copy the eight hashes to the query token
        vst1q_u32(&tok.split_block_hashes[0], hashes.val[0]);
        vst1q_u32(&tok.split_block_hashes[4], hashes.val[1]);

        // if (shuffle) std::shuffle(std::begin(tok.split_block_hashes), std::end(tok.split_block_hashes), std::default_random_engine{std::random_device()()});

        return tok;
    }
}