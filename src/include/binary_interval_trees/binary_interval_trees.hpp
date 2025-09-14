#ifndef BF_EDS_NC_BINARY_INTERVAL_TREES_HPP
#define BF_EDS_NC_BINARY_INTERVAL_TREES_HPP
#include <vector>

namespace binary_interval_trees {
    template<typename T>
    struct range {
        T min, max;
    };

    struct nodeID {
        uint8_t* ID;
        int8_t IDLen;
        ~nodeID() {delete[] ID;};
    };

    std::array<__uint128_t, 65> calculateCoverageSetForValueArray(uint64_t v, int8_t treeHeight);
    std::vector<__uint128_t> calculateCoverageSetForValue(uint64_t v, int8_t treeHeight);
    std::array<__uint128_t, 65> calculateCoverageSetForValueNaive(uint64_t v, int8_t sBits);
    std::vector<__uint128_t> calculateMinimumCoverageSetForRangeLu(range<uint64_t> r, int8_t sBits);
    std::vector<__uint128_t> calculateMinimumCoverageSetForRange(range<uint64_t> r, int8_t sBits);
    std::vector<__uint128_t> calculateMinimumCoverageSetForRangeBottomUp(range<uint64_t> r, int8_t sBits);

    // calculateNodeID calculates the nodes ID using the given bitset and number of significant bits. Uses algorithm
    // described in "Privacy-Preserving Logarithmic-time Search on Encrypted Data in Cloud"
    inline __uint128_t calculateNodeID(uint64_t b, int8_t depth) {
        __uint128_t id = 0;
        __uint128_t e;

        // Perform summation for all bits set at this depth in the tree
        for (uint64_t i = 0; i < depth; i++) {
            e = ((__uint128_t)1 << i); // Calculate 2^i using bitshifting

            // Perform the summation step. Use AND operator with e as mask
            // to grab the bit set at index i in the binary label b
            id += e + (e * (((b & e) != 0)));
        }

        return id;
    }

    // leafNodesAtEndOfPath returns the integer values of the two leaf nodes at the end of the path downwards from this node
    inline range<uint64_t> leafNodesAtEndOfPath(uint64_t startNode, int8_t sBits, uint64_t bitsToAdd) {
        // Left shift initial bitset by 'bitsToAdd' bits to make space for the bits we need to add
        startNode <<= bitsToAdd;
        uint64_t mask = (1ull << bitsToAdd)-1;
        if (bitsToAdd == 64) mask = ULLONG_MAX;

        // Use AND with inverted mask to set bits to 0 (min) and use OR with mask to set bits to 1 (max)
        return {startNode &= ~mask, startNode |= mask};
    }


}

#endif //BF_EDS_NC_BINARY_INTERVAL_TREES_HPP
