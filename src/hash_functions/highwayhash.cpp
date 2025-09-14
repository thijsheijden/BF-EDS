#include "arm_neon.h"
#include "highwayhash/highwayhash_target.h"
#include "highwayhash/instruction_sets.h"
#include "hash_functions/highwayhash.hpp"
#include "hash_functions/hash_functions.hpp"

namespace hash_functions {
    /**
     * For highwayhash k1 has to be 256 bits/32 bytes
     */
    void Highwayhash(const hfInput& in, uint64_t* hashes) {
        using namespace highwayhash;
        HH_ALIGNAS(32) HHKey key = {};
        memcpy(&key[0], &in.k1[0], 8);
        memcpy(&key[1], &in.k1[8], 8);
        memcpy(&key[2], &in.k1[16], 8);
        memcpy(&key[3], &in.k1[24], 8);
        HHResult256 res1;
        InstructionSets::Run<HighwayHash>(key, reinterpret_cast<const char*>(in.key), in.keyLen, &res1);

        if (in.k > 1) {
            // Re-hash res1 to get res2
            HHResult256 res2;
            char in2[32]{};
            memcpy(&in2[0], &res1, 32);
            InstructionSets::Run<HighwayHash>(key, in2, 32, &res2);

            // Calculate k hashes
            for (int i = 0; i < in.k; ++i) {
                hashes[i] = res1[0] + (i*res2[0]);
            }
        } else {
            memcpy(hashes, res1, 32);
        }
    }

    void Highwayhash64(const hfInput& in, uint64_t* hashes) {
        using namespace highwayhash;
        HH_ALIGNAS(32) HHKey key = {};
        memcpy(&key[0], &in.k1[0], 8);
        memcpy(&key[1], &in.k1[8], 8);
        memcpy(&key[2], &in.k1[16], 8);
        memcpy(&key[3], &in.k1[24], 8);
        HHResult256 res1;
        InstructionSets::Run<HighwayHash>(key, reinterpret_cast<const char*>(in.key), in.keyLen, &res1);

        if (in.k > 1) {
            // Re-hash res1 to get res2
            HHResult256 res2;
            char in2[32]{};
            memcpy(&in2[0], &res1, 32);
            InstructionSets::Run<HighwayHash>(key, in2, 32, &res2);

            // Calculate k hashes
            for (int i = 0; i < in.k; ++i) {
                hashes[i] = res1[0] + (i*res2[0]);
            }
        } else {
            hashes[0] = res1[0];
        }
    }

    /**
     * Same as Highwayhash but returns a single 64 bit hash result
     */
    uint64_t Highwayhash256(const hfInput& in) {
        using namespace highwayhash;
        HH_ALIGNAS(32) HHKey key = {};
        memcpy(&key[0], &in.k1[0], 8);
        memcpy(&key[1], &in.k1[8], 8);
        memcpy(&key[2], &in.k1[16], 8);
        memcpy(&key[3], &in.k1[24], 8);
        HHResult256 res;
        InstructionSets::Run<HighwayHash>(key, reinterpret_cast<const char*>(in.key), in.keyLen, &res);
        return res[0];
    }
}