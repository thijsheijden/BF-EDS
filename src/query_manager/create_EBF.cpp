/**
 * This file contains methods to generate different types of bloom filters and encrypt these using PRFs
 */

#include "query_manager.hpp"
#include "bloom_filter/blocked_bloom_filter.hpp"
#include "bloom_filter/blocked_bloom_filter_one_bucket.hpp"
#include "bloom_filter/256_bit_blocked_bloom_filter.hpp"
#include "bloom_filter/split_block_bloom_filter_no_multiply_shift_hash.hpp"

#include "openssl/evp.h"
#include "openssl/err.h"
#include "assert.h"

namespace BF_EDS_NC {
    inline void prependWithSymbolAndAddToBloomFilter(
            const std::vector<__uint128_t>& elems,
            bloom_filters::BloomFilter* bf,
            const uint8_t symbol,
            const key& k1) {
        // Create key byte buffer
        size_t IDBuffSize = 1+16+k1.len;
        std::unique_ptr<uint8_t[]> IDBuff(new uint8_t[IDBuffSize]); // 1 byte for symbol, 16 bytes for the max ID and x bytes for the key
        IDBuff[0] = symbol;
        memcpy(&IDBuff[17], k1.k.get(), k1.len); // Leave indices 1-8 for node ID
        for (const __uint128_t e : elems) {
            memcpy(&IDBuff[1], &e, 16);
            bf->insert(IDBuff.get(), IDBuffSize, k1.k.get(), k1.len);
        }
    }

    inline void generateAndAddCoverageSetElementsToBloomFilter(
            binary_interval_trees::range<uint64_t> r, std::unique_ptr<bloom_filters::BloomFilter>& bf, size_t sBits, key& k1) {
        auto pBlockMin = binary_interval_trees::calculateCoverageSetForValue(r.min, sBits);
        auto pBlockMax = binary_interval_trees::calculateCoverageSetForValue(r.max, sBits);

        // Place the nodes from the sets in the bloom filter. Prepend the nodes in the two sets with distinct symbols.
        uint8_t cMin = '*';
        uint8_t cMax = '@';
        prependWithSymbolAndAddToBloomFilter(pBlockMin, bf.get(), cMin, k1);
        prependWithSymbolAndAddToBloomFilter(pBlockMax, bf.get(), cMax, k1);
    }

    template<>
    std::unique_ptr<bloom_filters::BloomFilter> QueryManager::CreateEBF<bloom_filters::BASIC>(uint64_t blockID,
           binary_interval_trees::range<uint64_t> blockRange, BF_ENCRYPTION_METHOD encryption_method) {
        std::unique_ptr<bloom_filters::BloomFilter> bf(new bloom_filters::BasicBloomFilter(m, k, bloomFilterHashFunction));
        generateAndAddCoverageSetElementsToBloomFilter(blockRange, bf, this->sBits, this->k1);

        if (encryption_method == XOR) {
            // Use k2 to generate a new position key for each BF position
            std::vector<uint64_t> F2HashRes(1);
            std::vector<uint64_t> kPosHashRes(1);

            // Construct buffer for input of F1 consisting of pos and k2
            size_t F1ResBuffSize = 8+k2.len; // 8 bytes for pos (i) and 16 bytes for k2
            std::unique_ptr<uint8_t[]> F1ResBuff(new uint8_t[F1ResBuffSize]);
            memcpy(&F1ResBuff[8], k2.k.get(), k2.len); // Copy k2 into the buffer, leave first 8 bytes for pos

            // Construct buffer for input to F2 consisting of kPos and blockID
            size_t F2ResBuffSize = 8+8; // 8 bytes for kPos and 8 bytes for blockID
            std::vector<uint8_t> F2ResBuff(F2ResBuffSize); // [kPos, blockID]
            memcpy(&F2ResBuff[8], &blockID, 8); // Copy block ID into buffer, leave first 8 bytes for kPos

            for (uint64_t i = 0; i < bf->m; ++i) {
                memcpy(&F1ResBuff[0], &i, 8);
                F1({F1ResBuff.get(), F1ResBuffSize, 1, k1.k.get(), k1.len}, kPosHashRes.data());

                memcpy(&F2ResBuff[0], kPosHashRes.data(), 8);
                F2({F2ResBuff.data(), F2ResBuffSize, 1, k1.k.get(), k1.len}, F2HashRes.data());

                auto b = (F2HashRes[0] & 1);
                auto posVal = bf->get(i) != b;

                bf->set(i, posVal); // Perform XOR on result of f2 and bloom filter value at i. Use modulo 2 to get value of last bit of f2 result.
            }
        }

        return bf;
    }

    template<>
    std::unique_ptr<bloom_filters::BloomFilter> QueryManager::CreateEBF<bloom_filters::BLOCKED>(uint64_t blockID,
           binary_interval_trees::range<uint64_t> blockRange, BF_ENCRYPTION_METHOD encryption_method) {
        std::unique_ptr<bloom_filters::BloomFilter> bf(new bloom_filters::BlockedBloomFilter(m, k, bloomFilterHashFunction));
        generateAndAddCoverageSetElementsToBloomFilter(blockRange, bf, this->sBits, this->k1);

        // Cast abstract BloomFilter to blocked bloom filter
        auto bbf = reinterpret_cast<bloom_filters::BlockedBloomFilter*>(bf.get());

        // Use k2 to generate a new position key for each BF block idx
        std::unique_ptr<uint64_t> F2HashRes(new uint64_t);
        std::unique_ptr<uint64_t> kPosHashRes(new uint64_t);

        // Construct buffer for input of F1 consisting of pos and k2
        size_t F1ResBuffSize = 8+k2.len; // 8 bytes for block idx
        std::unique_ptr<uint8_t[]> F1ResBuff(new uint8_t[F1ResBuffSize]);
        memcpy(&F1ResBuff[8], k2.k.get(), k2.len); // Copy k2 into the buffer, leave first 8 bytes for block idx

        // Construct buffer for input to F2 consisting of kPos and blockID
        size_t F2ResBuffSize = 8+8; // 8 bytes for kPos and 8 bytes for blockID
        std::unique_ptr<uint8_t[]> F2ResBuff(new uint8_t[F2ResBuffSize]); // [kPos, blockID]
        memcpy(&F2ResBuff[8], &blockID, 8); // Copy block ID into buffer, leave first 8 bytes for kPos

        for (uint64_t i = 0; i < bbf->numBlocks; ++i) {
            memcpy(&F1ResBuff[0], &i, 8);
            F1({F1ResBuff.get(), F1ResBuffSize, 1, k1.k.get(), k1.len}, kPosHashRes.get());

            memcpy(&F2ResBuff[0], kPosHashRes.get(), 8);
            F2({F2ResBuff.get(), F2ResBuffSize, 1, k1.k.get(), k1.len}, F2HashRes.get());

            uint64_t b = (*F2HashRes & 1);

            // Create mask of 64*b values, if b = 1 then the value should be all 1s, if b = 0 then value should be all 0s
            uint64_t mask = b ? ULLONG_MAX : 0;

            // Get the data block, XOR it with the mask and update in bitset
            bbf->setBlockByIdx(i, (bbf->getBlockByIdx(i)) ^ mask);
        }

        return bf;
    }

    template<>
    std::unique_ptr<bloom_filters::BloomFilter> QueryManager::CreateEBF<bloom_filters::BLOCKED_ONE_BUCKET>(uint64_t blockID,
           binary_interval_trees::range<uint64_t> blockRange, BF_ENCRYPTION_METHOD encryption_method) {
        std::unique_ptr<bloom_filters::BloomFilter> bf(new bloom_filters::BlockedBloomFilterOneBucket(m, k, bloomFilterHashFunction));
        generateAndAddCoverageSetElementsToBloomFilter(blockRange, bf, this->sBits, this->k1);

        if (encryption_method == XOR) {
            // Cast abstract BloomFilter to blocked bloom filter
            auto bbf = reinterpret_cast<bloom_filters::BlockedBloomFilterOneBucket<uint64_t>*>(bf.get());

            // Use k2 to generate a new position key for each BF block idx
            std::unique_ptr<uint64_t> F2HashRes(new uint64_t);
            std::unique_ptr<uint64_t> kPosHashRes(new uint64_t);

            // Construct buffer for input of F1 consisting of pos and k2
            size_t F1ResBuffSize = 8+k2.len; // 8 bytes for block idx
            std::unique_ptr<uint8_t[]> F1ResBuff(new uint8_t[F1ResBuffSize]);
            memcpy(&F1ResBuff[8], k2.k.get(), k2.len); // Copy k2 into the buffer, leave first 8 bytes for block idx

            // Construct buffer for input to F2 consisting of kPos and blockID
            size_t F2ResBuffSize = 8+8; // 8 bytes for kPos and 8 bytes for blockID
            std::unique_ptr<uint8_t[]> F2ResBuff(new uint8_t[F2ResBuffSize]); // [kPos, blockID]
            memcpy(&F2ResBuff[8], &blockID, 8); // Copy block ID into buffer, leave first 8 bytes for kPos

            for (uint64_t i = 0; i < bbf->numBlocks; ++i) {
                memcpy(&F1ResBuff[0], &i, 8);
                F1({F1ResBuff.get(), F1ResBuffSize, 1, k1.k.get(), k1.len}, kPosHashRes.get());

                memcpy(&F2ResBuff[0], kPosHashRes.get(), 8);
                F2({F2ResBuff.get(), F2ResBuffSize, 1, k1.k.get(), k1.len}, F2HashRes.get());

                uint64_t b = (*F2HashRes & 1);

                // Create mask of 64*b values, if b = 1 then the value should be all 1s, if b = 0 then value should be all 0s
                uint64_t mask = b ? ULLONG_MAX : 0;

                // Get the data block, XOR it with the mask and update in bitset
                bbf->setBlockByIdx(i, (bbf->getBlockByIdx(i)) ^ mask);
            }
        }

        return bf;
    }

    void encrypt_bloom_filter_using_aes(int num_blocks, std::vector<uint32x4x2_t>& blocks, BF_EDS_NC::key& aes_key) {
        // Encrypt the bloom filter bitset using AES CBC 256
        EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();
        EVP_CIPHER_CTX_set_padding(ctx, 0);  // Disables padding

        int len;

        // Create empty IV
        std::vector<uint8_t> iv(16);
        std::vector<uint8_t> encrypted_blocks(num_blocks * 32);

        EVP_EncryptInit_ex(ctx, EVP_aes_256_cbc(), nullptr, aes_key.k.get(), iv.data());
        EVP_EncryptUpdate(ctx, reinterpret_cast<unsigned char*>(encrypted_blocks.data()), &len,
                          reinterpret_cast<const unsigned char*>(blocks.data()), num_blocks * 32); // Multiply numBlocks by 32 to get the number of bytes (256/8)
        EVP_EncryptFinal_ex(ctx, reinterpret_cast<unsigned char*>(encrypted_blocks.data() + len), &len);
        EVP_CIPHER_CTX_free(ctx);

        memcpy(blocks.data(), encrypted_blocks.data(), encrypted_blocks.size());
    }

    void encrypt_bloom_filter_using_xor(std::unique_ptr<bloom_filters::BloomFilter>* bf,
                BF_EDS_NC::key& k1, BF_EDS_NC::key& k2, uint64_t block_ID,
                hash_functions::hash_func_signature F1, hash_functions::hash_func_signature F2) {
        // Cast abstract BloomFilter to blocked bloom filter
        auto bbf = reinterpret_cast<bloom_filters::BlockedBloomFilterParquet *>(bf->get());

        // Use k2 to generate a new position key for each BF block idx
        std::unique_ptr<uint64_t> F2HashRes(new uint64_t);
        std::unique_ptr<uint64_t> kPosHashRes(new uint64_t);

        // Construct buffer for input of F1 consisting of pos and k2
        size_t F1ResBuffSize = 8 + k2.len; // 8 bytes for block idx
        std::unique_ptr<uint8_t[]> F1ResBuff(new uint8_t[F1ResBuffSize]);
        memcpy(&F1ResBuff[8], k2.k.get(), k2.len); // Copy k2 into the buffer, leave first 8 bytes for block idx

        // Construct buffer for input to F2 consisting of kPos and blockID
        size_t F2ResBuffSize = 8 + 8; // 8 bytes for kPos and 8 bytes for blockID
        std::unique_ptr<uint8_t[]> F2ResBuff(new uint8_t[F2ResBuffSize]); // [kPos, blockID]
        memcpy(&F2ResBuff[8], &block_ID, 8); // Copy block ID into buffer, leave first 8 bytes for kPos

        for (uint64_t i = 0; i < bbf->numBlocks; i++) {
            // Get the 256 bit block
            uint32x4x2_t *block = bbf->GetBlockByIdx(i);

            memcpy(&F1ResBuff[0], &i, 8);
            F1({F1ResBuff.get(), F1ResBuffSize, 1, k1.k.get(), k1.len}, kPosHashRes.get());

            memcpy(&F2ResBuff[0], kPosHashRes.get(), 8);
            F2({F2ResBuff.get(), F2ResBuffSize, 1, k1.k.get(), k1.len}, F2HashRes.get());

            uint64_t b = (*F2HashRes & 1);

            // Create mask of uint32x4_t b values, if b = 1 then the value should be all 1s, if b = 0 then value should be all 0s
            // Store this mask in the vector, with which we can perform a single SIMD XOR operation per 256 bit block
            uint32_t mask = b ? UINT_MAX : 0;

            // Perform XOR on all values, since block is a pointer it is updated automatically
            uint32x4_t m = vdupq_n_u32(mask);
            block->val[0] = veorq_u32(block->val[0], m);
            block->val[1] = veorq_u32(block->val[1], m);
        }
    }

    template<>
    std::unique_ptr<bloom_filters::BloomFilter> QueryManager::CreateEBF<bloom_filters::BLOCKED_PARQUET>(uint64_t blockID,
           binary_interval_trees::range<uint64_t> blockRange, BF_ENCRYPTION_METHOD encryption_method) {
        std::unique_ptr<bloom_filters::BloomFilter> bf(new bloom_filters::BlockedBloomFilterParquet(this->m));
        generateAndAddCoverageSetElementsToBloomFilter(blockRange, bf, this->sBits, this->k1);

        switch (encryption_method) {
            case NONE:
                break;
            case AES: {
                auto* bbf = reinterpret_cast<bloom_filters::BlockedBloomFilterParquet*>(bf.get());
                encrypt_bloom_filter_using_aes(bbf->numBlocks, bbf->blocks, this->aes_key);
                break;
            }
            case XOR:
                encrypt_bloom_filter_using_xor(&bf, this->k1, this->k2, blockID, this->F1, this->F2);
                break;
        }

        return bf;
    }

    template<>
    std::unique_ptr<bloom_filters::BloomFilter> QueryManager::CreateEBF<bloom_filters::SPLIT_BLOCK_NO_MULTIPLY_SHIFT>(uint64_t blockID,
                                                                                                        binary_interval_trees::range<uint64_t> blockRange, BF_ENCRYPTION_METHOD encryption_method) {
        std::unique_ptr<bloom_filters::BloomFilter> bf(new bloom_filters::SplitBlockBloomFilterNoMultiplyShiftHash(this->m));
        generateAndAddCoverageSetElementsToBloomFilter(blockRange, bf, this->sBits, this->k1);

        switch (encryption_method) {
            case NONE:
                break;
            case AES: {
                auto* bbf = reinterpret_cast<bloom_filters::SplitBlockBloomFilterNoMultiplyShiftHash*>(bf.get());
                encrypt_bloom_filter_using_aes(bbf->numBlocks, bbf->blocks, this->aes_key);
                break;
            }
            case XOR:
                encrypt_bloom_filter_using_xor(&bf, this->k1, this->k2, blockID, this->F1, this->F2);
                break;
        }

        return bf;
    }

    void decryptAESEncryptedBlocks(int num_blocks, std::vector<uint32x4x2_t>& blocks, key& aes_key_) {
        EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();
        EVP_CIPHER_CTX_set_padding(ctx, 0);  // Disables padding
        if (!ctx) {
            std::fprintf(stderr, "Failed to initialize EVP cipher ctx.");
        }

        int len;
        std::vector<uint8_t> iv(16);
        std::vector<uint8_t> plaintext_blocks(num_blocks * 32);

        if (!EVP_DecryptInit_ex(ctx, EVP_aes_256_cbc(), nullptr, aes_key_.k.get(), iv.data())) {
            std::fprintf(stderr, "Failed to init decryption.");
        }
        EVP_DecryptUpdate(ctx, reinterpret_cast<unsigned char*>(plaintext_blocks.data()), &len,
                          reinterpret_cast<const unsigned char*>(blocks.data()), num_blocks * 32); // Multiply numBlocks by 32 to get the number of bytes (256/8)
        EVP_DecryptFinal_ex(ctx, reinterpret_cast<unsigned char*>(plaintext_blocks.data() + len), &len);
        EVP_CIPHER_CTX_free(ctx);

        memcpy(blocks.data(), plaintext_blocks.data(), plaintext_blocks.size());
    }

    template<>
    void QueryManager::DecryptEncryptedBF<bloom_filters::BLOCKED_PARQUET>(key& aes_key_, std::unique_ptr<bloom_filters::BloomFilter>& encrypted_bf) {
        auto* bbf = reinterpret_cast<bloom_filters::BlockedBloomFilterParquet*>(encrypted_bf.get());
        decryptAESEncryptedBlocks(bbf->numBlocks, bbf->blocks, aes_key_);
    }

    template<>
    void QueryManager::DecryptEncryptedBF<bloom_filters::SPLIT_BLOCK_NO_MULTIPLY_SHIFT>(key& aes_key_, std::unique_ptr<bloom_filters::BloomFilter>& encrypted_bf) {
        auto* bbf = reinterpret_cast<bloom_filters::SplitBlockBloomFilterNoMultiplyShiftHash*>(encrypted_bf.get());
        decryptAESEncryptedBlocks(bbf->numBlocks, bbf->blocks, aes_key_);
    }
}