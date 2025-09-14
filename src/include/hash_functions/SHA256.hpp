#ifndef BF_EDS_NC_SHA256_HPP
#define BF_EDS_NC_SHA256_HPP

#include "openssl/sha.h"
#include "openssl/evp.h"
#include "hash_functions.hpp"

namespace hash_functions {
    inline void SHA256(const hfInput& in, uint64_t* hashes) {
//        counters::GlobalCounter::GetInstance()->IncrementCount("SHA256");
        const EVP_MD* md = EVP_sha256();
        EVP_MD_CTX* ctx = EVP_MD_CTX_new();
        EVP_DigestInit(ctx, md);
        EVP_DigestUpdate(ctx, in.key, in.keyLen);

        std::array<uint8_t, SHA256_DIGEST_LENGTH> res1{};
        unsigned int res1Length;
        EVP_DigestFinal_ex(ctx, res1.data(), &res1Length);

        // Convert first 4 bytes of res1 to 32 bit integer
        uint32_t res1Int;
        memcpy(&res1Int, res1.data(), 4);

        if (in.k > 1) {
            EVP_DigestInit(ctx, md);
            EVP_DigestUpdate(ctx, res1.data(), res1Length);

            std::array<uint8_t, SHA256_DIGEST_LENGTH> res2{};
            unsigned int res2Length;
            EVP_DigestFinal_ex(ctx, res2.data(), &res2Length);

            uint32_t res2Int;
            memcpy(&res2Int, res2.data(), 4);

            for (int i = 0; i < in.k; ++i) {
                hashes[i] = res1Int + (i*res2Int);
            }
        } else {
            hashes[0] = res1Int;
        }

        EVP_MD_CTX_free(ctx);
    }
}

#endif //BF_EDS_NC_SHA256_HPP
