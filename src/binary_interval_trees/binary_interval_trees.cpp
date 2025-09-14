#include "binary_interval_trees/binary_interval_trees.hpp"
#include "private/global_counter.hpp"
#include "queue"

namespace binary_interval_trees {
    // calculateCoverageSetForValue calculates the coverage set (path from root to leaf node v) for the given value v
    std::vector<__uint128_t> calculateCoverageSetForValue(uint64_t v, int8_t treeHeight) {
        // Create coverage set vector and add root node ID to coverage set (will always be present, no need to compute)
        std::vector<__uint128_t> coverageSet;
        coverageSet.reserve(treeHeight + 1);
        coverageSet[0] = 0; // Add root node to set

        // Going from root to the leaf node follows the pattern
        // ID = (ID * 2) + v[|v|] (value of rightmost bit at that depth)
        __uint128_t currentNodeID = 0; // Set current node to root node
        // uint64_t mask = 1ull << (treeHeight - 1);
        for (int8_t idx = 0; idx < treeHeight; idx++) {
            currentNodeID = (currentNodeID << 1) // Multiply current node ID by two
                + (1 // Add 1 to this ID
                + ((v & ((__uint128_t)1 << (treeHeight - idx - 1))) != 0)); // Add 1 if bit at this depth is set, 0 otherwise
            coverageSet.push_back(currentNodeID);
            // currentNodeID = (currentNodeID << 1) + 1 + ((v & mask) != 0); // Multiply current node ID by two
            // coverageSet[idx + 1] = currentNodeID;
            // mask >>= 1;
        }

        return coverageSet;
    }

    // calculateCoverageSetForValue calculates the coverage set (path from root to leaf node v) for the given value v
    std::array<__uint128_t, 65> calculateCoverageSetForValueArray(uint64_t v, int8_t treeHeight) {
        // Create coverage set vector and add root node ID to coverage set (will always be present, no need to compute)
        // std::vector<__uint128_t> coverageSet;
        std::array<__uint128_t, 65> coverageSet{};
        coverageSet[0] = 0;

        // Going from root to the leaf node follows the pattern
        // ID = (ID * 2) + v[|v|] (value of rightmost bit at that depth)
        __uint128_t currentNodeID = 0; // Set current node to root node
        uint64_t mask = 1ull << (treeHeight - 1);
        for (int8_t idx = 0; idx < treeHeight; idx++) {
            currentNodeID = (currentNodeID << 1) + 1 + ((v & mask) != 0); // Multiply current node ID by two
            coverageSet[idx + 1] = currentNodeID;
            mask >>= 1;
        }

        return coverageSet;
    }

    // Calculates the coverage set for the node v, instead of iterating the IDs themselves it just calculates the node ID
    // calculation function each iteration, which one would expect to be slower
    std::array<__uint128_t, 65> calculateCoverageSetForValueNaive(uint64_t v, int8_t treeHeight) {
        // Create coverage set vector and add root node ID to coverage set (will always be present, no need to compute)
        std::array<__uint128_t, 65> coverageSet{};
        coverageSet[0] = 0;

        // Going from root to the leaf node follows the pattern
        // ID = (ID * 2) + v[|v|] (value of rightmost bit at that depth)
        for (int8_t idx = 0; idx < treeHeight; idx++) {
            coverageSet[idx + 1] = calculateNodeID(v, treeHeight - idx);
            v >>= 1;
        }

        return coverageSet;
    }

    // calculateMinimumCoverageSetForRange calculates the minimum coverage set for the given range. This implementation works
    // from the bottom-up, as opposed to the implementation by Lu which works top-down.
    std::vector<__uint128_t> calculateMinimumCoverageSetForRange(range<uint64_t> r, int8_t sBits) {
        // Result vector to store the minimum coverage set (MCS)
        std::vector<__uint128_t> MCS;
        MCS.reserve(sBits + 1);

        // Start with the leftmost value of range 'r'
        uint64_t currentNode = r.min;

        while (true) {
            // Binary search initialization, range is from leaf node parent -> root
            int8_t low = 1, high = sBits, level = 0;

            // pRange will store the leaf node coverage of the current candidate node
            // level = 0 initially → leaf node
            range pRange = leafNodesAtEndOfPath(currentNode, sBits, level);

            // counters::GlobalCounter::GetInstance()->IncrementCount("nodes_visited");

            // Binary search to find the largest subtree rooted at (currentNode >> level)
            // such that its covered leaves lie fully within [r.min, r.max]
            while (low <= high && pRange.min >= r.min && pRange.max < r.max) {
                int8_t mid = high + low / 2;
                range nextRange = leafNodesAtEndOfPath(currentNode >> mid, sBits, mid);

                // counters::GlobalCounter::GetInstance()->IncrementCount("nodes_visited");

                // If this subtree covers exclusively the range 'r' it's a candidate
                if (nextRange.min >= r.min && nextRange.max <= r.max) {
                    // Promote level up to mid and continue searching for a larger subtree
                    level = mid;
                    pRange = nextRange;
                    low = mid + 1;
                } else {
                    // Otherwise reduce the range to search for a smaller valid subtree
                    high = mid - 1;
                }
            }

            // Right shift the current leaf node by 'level' to move to the
            // parent node at the level where binary search terminated
            currentNode >>= level;
            MCS.push_back(calculateNodeID(currentNode, sBits - level));

            // Advance currentNode past the covered range of the added node
            currentNode = pRange.max + 1;

            // Stop when we’ve fully covered the target range
            if (pRange.max == r.max) break;
        }

        return MCS;
    }


    // calculateMinimumCoverageSetForValue calculates the minimum coverage set for the given value using the algorithm
    // described in "Privacy-Preserving Logarithmic-time Search on Encrypted Data in Cloud"
    // sBits is the number of significant bits the tree uses (e.g. 64 for the full 64 bit range)
    std::vector<__uint128_t> calculateMinimumCoverageSetForRangeLu(range<uint64_t> r, int8_t sBits) {
        struct ITreeNode {
            uint64_t v;
            int8_t sBits; // Number of significant bits in the bitset (0 at root, 64 at leaf given max value in tree is 2^64)
        };

        // Size of MCS can be estimated to be Log(T) according to DanDan/Marten
        std::vector<__uint128_t> MCS;
        MCS.reserve(sBits + 1);

        // Create queue and push the root node to the queue
        std::queue<ITreeNode> q;
        q.push({0, 0});

        ITreeNode v{};
        while (!q.empty()) {
            // Grab the first item from the queue
            v = q.front();
            q.pop();

            // counters::GlobalCounter::GetInstance()->IncrementCount("nodes_visited");

            // Determine the left- and right-most child leaf nodes from this node
            range LC = leafNodesAtEndOfPath(v.v, sBits, sBits - v.sBits);

            // If the integer values of these leaves are strictly within the search range r this node is part of the MCS
            if (LC.max <= r.max && LC.min >= r.min) {
                MCS.push_back(calculateNodeID(v.v, v.sBits));
            } else {
                // Push the children of this node to the queue if their bit count fits within the max bit count
                if (v.sBits < sBits) {
                    // Left shift by one
                    v.v <<= 1;

                    // Set last bit to 0 and 1 for left and rightmost children respectively
                    int8_t cSBits = v.sBits + 1; // Children have one more significant bit
                    ITreeNode c1 = {v.v &= ~1ull, cSBits};
                    ITreeNode c2 = {v.v |= 1ull, cSBits};

                    // Push children to the queue if their leaf coverage overlaps with the range
                    // counters::GlobalCounter::GetInstance()->IncrementCount("nodes_visited");
                    // counters::GlobalCounter::GetInstance()->IncrementCount("nodes_visited");
                    range c1LC = leafNodesAtEndOfPath(c1.v, sBits, sBits-cSBits);
                    range c2LC = leafNodesAtEndOfPath(c2.v, sBits, sBits-cSBits);
                    if (c1LC.min <= r.max && c1LC.max >= r.min) {
                        q.push(c1);
                    }
                    if (c2LC.min <= r.max && c2LC.max >= r.min) {
                        q.push(c2);
                    }
                }
            }
        }

        return MCS;
    }

    std::vector<__uint128_t> calculateMinimumCoverageSetForRangeBottomUp(range<uint64_t> r, int8_t sBits) {
        struct ITreeNode {
            uint64_t v;
            int8_t sBits; // Number of significant bits in the bitset (0 at root, 64 at leaf given max value in tree is 2^64)
        };

        // Size of MCS can be estimated to be Log(T) according to DanDan/Marten
        std::vector<__uint128_t> MCS;
        MCS.reserve(sBits + 1);

        // Start at the min leaf node
        ITreeNode currentNode = {r.min, sBits};
        ITreeNode prevNode = currentNode;

        while (true) {
            // Determine the left- and right-most child leaf nodes of the current node
            range LC = leafNodesAtEndOfPath(currentNode.v, sBits, sBits - currentNode.sBits);

            // counters::GlobalCounter::GetInstance()->IncrementCount("nodes_visited");

            // Keep moving up the path while the leaf coverage is still strictly within r
            while (LC.max <= r.max && LC.min >= r.min) {
                // Move to the parent by right shifting once
                prevNode = currentNode;
                currentNode.v >>= 1;
                currentNode.sBits -= 1;
                LC = leafNodesAtEndOfPath(currentNode.v, currentNode.sBits, sBits - currentNode.sBits);
                // counters::GlobalCounter::GetInstance()->IncrementCount("nodes_visited");
            }

            // Add the node to the MCS
            MCS.push_back(calculateNodeID(prevNode.v, prevNode.sBits));

            auto curMax = leafNodesAtEndOfPath(prevNode.v, sBits, sBits - prevNode.sBits).max;
            if (curMax < r.max) {
                // Move MCS start node to current node value + 1
                currentNode = {curMax + 1, sBits};
            } else {
                break;
            }
        }

        return MCS;
    }
}