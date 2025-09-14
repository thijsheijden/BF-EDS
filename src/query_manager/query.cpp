/**
* This file contains the query method, which uses a generated QueryToken to search an Encrypted Bloom Filter
*/

#include "query_manager.hpp"
#include "bloom_filter/blocked_bloom_filter.hpp"
#include "bloom_filter/blocked_bloom_filter_one_bucket.hpp"
#include "bloom_filter/256_bit_blocked_bloom_filter.hpp"
#include "bloom_filter/split_block_bloom_filter_no_multiply_shift_hash.hpp"

namespace BF_EDS_NC {
    template<>
    bool QueryManager::Query<bloom_filters::BASIC>(
            const QueryToken& qToken,
            std::unique_ptr<bloom_filters::BloomFilter>& EBF,
            uint64_t blockID, BF_ENCRYPTION_METHOD encryption_method) {
        std::array<uint8_t, 16> kPosBlockIDBuff{}; // 8 bytes for kPos and 8 bytes for blockID
        memcpy(&kPosBlockIDBuff[8], &blockID, 8); // Copy block ID into buffer, leave first 8 bytes for kPos
        std::vector<uint64_t> F2Res(1);

        int intersections = 0;
        int bitVal;
        for (const auto& tok : qToken.tokens) {
            int bCount = 0;
            for (const auto& e : tok.elems) {
                if (encryption_method == XOR) {
                    memcpy(&kPosBlockIDBuff[0], &e.second, 8);
                    F2({kPosBlockIDBuff.data(), 16, 1, k1.k.get(), k1.len}, F2Res.data());
                    counters::GlobalCounter::GetInstance()->IncrementCount("f2_invocs");
                    bitVal = (EBF->get(e.first) != (F2Res[0] & 1));
                } else {
                    auto v = EBF->get(e.first);
                    bitVal = (v != 0);
                }
                if (bitVal == 0) break; // Early termination of this loop, ALL elems inside tok to match
                bCount += bitVal;
            }
            counters::GlobalCounter::GetInstance()->IncrementCount(std::to_string(bCount));
            if (bCount == k) intersections++;
            if (intersections >= 2) return true;
        }

        return false;
    }

    template<>
    bool QueryManager::Query<bloom_filters::BLOCKED>(
            const QueryToken& qToken,
            std::unique_ptr<bloom_filters::BloomFilter>& EBF,
            uint64_t blockID, BF_ENCRYPTION_METHOD encryption_method) {
        // Cast EBF to blocked bloom filter
        auto bEBF = reinterpret_cast<bloom_filters::BlockedBloomFilter*>(EBF.get());

        // Create buffers
        std::array<uint8_t, 16> kPosBlockIDBuff{}; // 8 bytes for kPos and 8 bytes for blockID
        memcpy(&kPosBlockIDBuff[8], &blockID, 8); // Copy block ID into buffer, leave first 8 bytes for kPos
        uint64_t F2Res;

        int intersections = 0;
        for (const auto& tok : qToken.tokens) {
            int bCount = 0;
            uint64_t block = bEBF->getBlockByIdx(tok.block1Idx);
            uint64_t queryMask = 0;

            memcpy(&kPosBlockIDBuff[0], &tok.elems[0].second, 8);
            F2({kPosBlockIDBuff.data(), 16, 1, k1.k.get(), k1.len}, &F2Res);
            counters::GlobalCounter::GetInstance()->IncrementCount("F2");
            uint64_t blockMask = (F2Res & 1) ? ULLONG_MAX : 0;
            for (int i = 0; i < (k/2); i++) {
                queryMask |= (1ull << (tok.elems[i].first & 63)); // Get the idx in the block and add to the query mask
            }

            // Perform XOR on the data block and the block mask
            bCount += ((block ^ blockMask) & queryMask) == queryMask;
            if (bCount == 0) continue;

            block = bEBF->getBlockByIdx(tok.block2Idx);
            memcpy(&kPosBlockIDBuff[0], &tok.elems[(k/2)].second, 8);
            F2({kPosBlockIDBuff.data(), 16, 1, k1.k.get(), k1.len}, &F2Res);
            counters::GlobalCounter::GetInstance()->IncrementCount("F2");
            blockMask = (F2Res & 1) ? ULLONG_MAX : 0;
            queryMask = 0;
            for (int i = (k/2); i < k; i++) {
                queryMask |= (1ull << (tok.elems[i].first & 63)); // Get the idx in the block and add to the query mask
            }

            // Perform XOR on the data block and the block mask
            bCount += ((block ^ blockMask) & queryMask) == queryMask;

            if (bCount == 2) intersections++;
            if (intersections >= 2) return true;
        }

        return false;
    }

    template<>
    bool QueryManager::Query<bloom_filters::BLOCKED_ONE_BUCKET>(
            const QueryToken& qToken,
            std::unique_ptr<bloom_filters::BloomFilter>& EBF,
            uint64_t blockID, BF_ENCRYPTION_METHOD encryption_method) {
        // Cast EBF to blocked bloom filter
        auto bEBF = reinterpret_cast<bloom_filters::BlockedBloomFilterOneBucket<uint64_t>*>(EBF.get());

        // Create buffers
        std::array<uint8_t, 16> kPosBlockIDBuff{}; // 8 bytes for kPos and 8 bytes for blockID
        memcpy(&kPosBlockIDBuff[8], &blockID, 8); // Copy block ID into buffer, leave first 8 bytes for kPos
        uint64_t F2Res;

        std::map<int, uint64_t> block_masks{}; // Map to keep track of blocks that have already been 'decrypted'
        int intersections = 0;
        for (const auto& tok : qToken.tokens) {
            uint64_t block = bEBF->getBlockByIdx(tok.block1Idx);
            uint64_t queryMask = 0;

            for (int i = 0; i < k; i++) {
                queryMask |= (1ull << (tok.elems[i].first)); // Get the idx in the block and add to the query mask
            }

            if (encryption_method == XOR) {
                uint64_t blockMask = 0;
                if (!block_masks.count(tok.block1Idx)) {
                    memcpy(&kPosBlockIDBuff[0], &tok.elems[0].second, 8);
                    F2({kPosBlockIDBuff.data(), 16, 1, k1.k.get(), k1.len}, &F2Res);
                    // counters::GlobalCounter::GetInstance()->IncrementCount("f2_invocs");
                    blockMask = (F2Res & 1) ? ULLONG_MAX : 0;
                    block_masks[tok.block1Idx] = blockMask;
                } else {
                    blockMask = block_masks[tok.block1Idx];
                }

                // Perform XOR on the data block and the block mask
                if (((block ^ blockMask) & queryMask) == queryMask) intersections++;
            } else {
                if ((block & queryMask) == queryMask) intersections++;
            }

            if (intersections >= 2) return true;
        }

        return false;
    }

    template<>
    bool QueryManager::Query<bloom_filters::BLOCKED_PARQUET>(
            const QueryToken& qToken,
            std::unique_ptr<bloom_filters::BloomFilter>& EBF,
            uint64_t blockID, BF_ENCRYPTION_METHOD encryption_method) {
        // Cast EBF to Parquet blocked bloom filter
        auto bEBF = reinterpret_cast<bloom_filters::BlockedBloomFilterParquet*>(EBF.get());

        // Create buffers
        std::array<uint8_t, 16> kPosBlockIDBuff{}; // 8 bytes for kPos and 8 bytes for blockID
        memcpy(&kPosBlockIDBuff[8], &blockID, 8); // Copy block ID into buffer, leave first 8 bytes for kPos
        uint64_t F2Res[4];

        std::map<int, uint32x4x2_t> decrypted_blocks_idxs{}; // Map to keep track of blocks that have already been 'decrypted'
        int intersections = 0;
        for (const auto& tok : qToken.tokens) {
            uint32x4x2_t block = *bEBF->getBlock(tok.hash);
            auto mask = bEBF->constructMask(tok.hash);

            if (encryption_method == XOR) {
                if (!decrypted_blocks_idxs.count(tok.block1Idx)) { // Block has not been decrypted before
                    // XOR the block
                    memcpy(&kPosBlockIDBuff[0], &tok.k_pos, 8);
                    F2({kPosBlockIDBuff.data(), 16, 1, k1.k.get(), k1.len}, &F2Res[0]);
                    // counters::GlobalCounter::GetInstance()->IncrementCount("f2_invocs");

                    uint64_t b = (F2Res[0] & 1);
                    uint32_t bit_mask = b ? UINT_MAX : 0;

                    // Perform XOR on all values
                    uint32x4_t m = vdupq_n_u32(bit_mask);
                    block.val[0] = veorq_u32(block.val[0], m);
                    block.val[1] = veorq_u32(block.val[1], m);
                    decrypted_blocks_idxs[tok.block1Idx] = block;
                } else {
                    block = decrypted_blocks_idxs[tok.block1Idx];
                }
            }

            // Perform AND between the block and mask
            auto res1 = vandq_u32(block.val[0], mask.val[0]);
            auto res2 = vandq_u32(block.val[1], mask.val[1]);

            /** If the AND result and the mask are the same, the element is in the block
             * vceqq_u32 -> Compares two uint32x4_t values, for each lane if the values are equal it sets that lane in
             * the result to 0xFFFFFFFF
             * vminvq_u32 -> Grabs the smallest value from the four lanes
             * If the smallest value is equal to UINT_MAX (0xFFFFFFFF) then all lanes were equal, and therefore the mask
             * and AND result are equal
            */
            auto in_block = (vminvq_u32(vceqq_u32(res1, mask.val[0])) == UINT_MAX) &&
                   (vminvq_u32(vceqq_u32(res2, mask.val[1])) == UINT_MAX);
            if (in_block) intersections++;
            if (intersections >= 2) return true;
        }

        return false;
    }

    template<>
    bool QueryManager::Query<bloom_filters::SPLIT_BLOCK_NO_MULTIPLY_SHIFT>(
            const QueryToken& qToken,
            std::unique_ptr<bloom_filters::BloomFilter>& EBF,
            uint64_t blockID, BF_ENCRYPTION_METHOD encryption_method) {
        // Cast EBF to Parquet blocked bloom filter
        auto bEBF = reinterpret_cast<bloom_filters::SplitBlockBloomFilterNoMultiplyShiftHash*>(EBF.get());

        int intersections = 0;
        for (const auto& tok : qToken.tokens) {
            // Convert the vector of hashes to single uint32x4x2_t element
            uint32x4x2_t hashes;
            hashes.val[0] = vld1q_u32(&tok.split_block_hashes[0]);
            hashes.val[1] = vld1q_u32(&tok.split_block_hashes[4]);

            // Get the block using the first hash and construct mask using full hash
            uint32x4x2_t block = *bEBF->getBlock(hashes.val[0][1]);
            auto mask = bEBF->constructMask(hashes);

            // Perform AND between the block and mask
            auto res1 = vandq_u32(block.val[0], mask.val[0]);
            auto res2 = vandq_u32(block.val[1], mask.val[1]);

            /** If the AND result and the mask are the same, the element is in the block
             * vceqq_u32 -> Compares two uint32x4_t values, for each lane if the values are equal it sets that lane in
             * the result to 0xFFFFFFFF
             * vminvq_u32 -> Grabs the smallest value from the four lanes
             * If the smallest value is equal to UINT_MAX (0xFFFFFFFF) then all lanes were equal, and therefore the mask
             * and AND result are equal
            */
            auto in_block = (vminvq_u32(vceqq_u32(res1, mask.val[0])) == UINT_MAX) &&
                            (vminvq_u32(vceqq_u32(res2, mask.val[1])) == UINT_MAX);
            if (in_block) intersections++;
            if (intersections >= 2) return true;
        }

        return false;
    }
}