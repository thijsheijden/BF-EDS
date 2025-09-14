#ifndef BF_EDS_NC_BLAKE3_HPP
#define BF_EDS_NC_BLAKE3_HPP

#include "blake3.h"
#include "hash_functions.hpp"

namespace hash_functions {
    inline void Blake3(const hfInput& in, uint64_t* hashes) {
        // Init hasher
        blake3_hasher blake3Hasher;
        blake3_hasher_init(&blake3Hasher);

        std::array<uint8_t, BLAKE3_OUT_LEN> res1{};
        blake3_hasher_update(&blake3Hasher, in.key, in.keyLen);
        blake3_hasher_finalize(&blake3Hasher, res1.data(), BLAKE3_OUT_LEN);

        uint64_t res1Int;
        memcpy(&res1Int, res1.data(), 8);

        if (in.k > 1) {
            std::array<uint8_t, BLAKE3_OUT_LEN> res2{};

            // Re-hash res1 to get res2
            blake3_hasher_reset(&blake3Hasher);
            blake3_hasher_update(&blake3Hasher, res1.data(), BLAKE3_OUT_LEN);
            blake3_hasher_finalize(&blake3Hasher, res2.data(), BLAKE3_OUT_LEN);

            uint64_t res2Int;
            memcpy(&res2Int, res2.data(), 8);

            // Calculate k hashes
            for (int i = 0; i < in.k; ++i) {
                hashes[i] = res1Int + (i*res2Int);
            }
        } else {
            hashes[0] = res1Int;
        }
    }
}

#endif //BF_EDS_NC_BLAKE3_HPP
