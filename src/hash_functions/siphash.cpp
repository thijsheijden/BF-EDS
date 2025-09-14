#include "highwayhash/sip_hash.h"
#include "hash_functions/hash_functions.hpp"
#include "hash_functions/siphash.hpp"

namespace hash_functions {
    /**
     * Siphash requires a 128 bit k1
     */
    void Siphash(const hfInput& in, uint64_t* hashes) {
        using namespace highwayhash;
        HH_ALIGNAS(16) HH_U64 key[2] = {};
        memcpy(&key[0], &in.k1[0], 8);
        memcpy(&key[1], &in.k1[8], 8);
        uint64_t res1 = SipHash(key, reinterpret_cast<const char*>(in.key), in.keyLen);

        if (in.k > 1) {
            // Re-hash res1 to get res2
            char in2[8]{};
            memcpy(&in2[0], &res1, 8);
            uint64_t res2 = SipHash(key, in2, 8);

            // Calculate k hashes
            for (int i = 0; i < in.k; ++i) {
                hashes[i] = res1 + (i*res2);
            }
        } else {
            hashes[0] = res1;
        }
    }
}
