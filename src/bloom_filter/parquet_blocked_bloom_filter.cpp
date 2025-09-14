#include "bloom_filter/256_bit_blocked_bloom_filter.hpp"

namespace bloom_filters {
        void BlockedBloomFilterParquet::insert(uint8_t *key, size_t keyLen,
           uint8_t *k1, size_t k1Len) {
            // Hash the item
            hash_functions::hfInput in = {key, keyLen, 1, k1, k1Len};
            uint64_t hash = hash_functions::Highwayhash256(in);

            // Determine block using most significant 32 bits from hash
            uint32x4x2_t* block = getBlock(hash);

            // Construct mask using multiply shift hashing
            uint32x4x2_t mask = constructMask(hash);

            /* Perform OR operation between the block and the mask,
             * since block is a pointer this operation directly updates
             * the block data
            */
            block->val[0] = vorrq_u32(block->val[0], mask.val[0]);
            block->val[1] = vorrq_u32(block->val[1], mask.val[1]);
        }

        bool BlockedBloomFilterParquet::check(uint8_t *key, size_t keyLen, uint8_t *k1, size_t k1Len) {
            // Hash the item
            uint64_t hash = hash_functions::Highwayhash256({key, keyLen, 1, k1, k1Len});

            // Determine block using most significant 32 bits from hash
            uint32x4x2_t* block = getBlock(hash);
            uint32x4x2_t mask = constructMask(hash);

            // Perform AND between the block and mask
            auto res1 = vandq_u32(block->val[0], mask.val[0]);
            auto res2 = vandq_u32(block->val[1], mask.val[1]);

            /** If the AND result and the mask are the same, the element is in the block
             * vceqq_u32 -> Compares two uint32x4_t values, for each lane if the values are equal it sets that lane in
             * the result to 0xFFFFFFFF
             * vminvq_u32 -> Grabs the smallest value from the four lanes
             * If the smallest value is equal to UINT_MAX (0xFFFFFFFF) then all lanes were equal, and therefore the mask
             * and AND result are equal
            */
            return (vminvq_u32(vceqq_u32(res1, mask.val[0])) == UINT_MAX) &&
                   (vminvq_u32(vceqq_u32(res2, mask.val[1])) == UINT_MAX);
        }
}