#ifndef BF_EDS_NC_AES_HPP
#define BF_EDS_NC_AES_HPP

#include "hash_functions.hpp"
#include "openssl/evp.h"
#include "openssl/sha.h"

namespace hash_functions {
    inline void AES256(const hfInput& in, uint64_t* hashes) {
        EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();
        uint8_t iv[16] = {0}; // TODO: What to do about the IV?
        EVP_EncryptInit(ctx, EVP_aes_256_cbc(), in.k1, iv);

        int res1Len = in.keyLen + 16; // One block longer than 'key'
        auto res1 = std::unique_ptr<uint8_t[]>(new uint8_t[res1Len]);
        EVP_EncryptUpdate(ctx, res1.get(), &res1Len, in.key, in.keyLen);
        EVP_EncryptFinal(ctx, res1.get(), &res1Len);

        // Convert first 4 bytes of res1 to 32 bit integer
        uint32_t res1Int;
        memcpy(&res1Int, res1.get(), 4);

        if (in.k > 1) {
            EVP_EncryptInit(ctx, EVP_aes_256_cbc(), res1.get(), iv);
            int res2Len = res1Len + 16; // One block longer than input
            auto res2 = std::unique_ptr<uint8_t[]>(new uint8_t[res2Len]);
            EVP_EncryptUpdate(ctx, res2.get(), &res2Len, res1.get(), res1Len);
            EVP_EncryptFinal(ctx, res2.get(), &res2Len);

            uint32_t res2Int;
            memcpy(&res2Int, res2.get(), 4);

            for (int i = 0; i < in.k; ++i) {
                hashes[i] = res1Int + (i*res2Int);
            }
        } else {
            hashes[0] = res1Int;
        }

        EVP_CIPHER_CTX_free(ctx);
    }


    inline void AES128(const hfInput& in, uint64_t* hashes) {
        EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();
        uint8_t iv[16] = {0}; // TODO: What to do about the IV?
        EVP_EncryptInit(ctx, EVP_aes_128_cbc(), in.k1, iv);

        int res1Len = in.keyLen + 16; // One block longer than 'key'
        auto res1 = std::unique_ptr<uint8_t[]>(new uint8_t[res1Len]);
        EVP_EncryptUpdate(ctx, res1.get(), &res1Len, in.key, in.keyLen);
        EVP_EncryptFinal(ctx, res1.get(), &res1Len);

        // Convert first 4 bytes of res1 to 32 bit integer
        uint32_t res1Int;
        memcpy(&res1Int, res1.get(), 4);

        if (in.k > 1) {
            EVP_EncryptInit(ctx, EVP_aes_128_cbc(), res1.get(), iv);
            int res2Len = res1Len + 16; // One block longer than input
            auto res2 = std::unique_ptr<uint8_t[]>(new uint8_t[res2Len]);
            EVP_EncryptUpdate(ctx, res2.get(), &res2Len, res1.get(), res1Len);
            EVP_EncryptFinal(ctx, res2.get(), &res2Len);

            uint32_t res2Int;
            memcpy(&res2Int, res2.get(), 4);

            for (int i = 0; i < in.k; ++i) {
                hashes[i] = res1Int + (i*res2Int);
            }
        } else {
            hashes[0] = res1Int;
        }

        EVP_CIPHER_CTX_free(ctx);
    }
}

#endif //BF_EDS_NC_AES_HPP
