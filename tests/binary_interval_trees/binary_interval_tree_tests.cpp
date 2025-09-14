#include "gtest/gtest.h"
#include "gmock/gmock.h"
#include "binary_interval_trees/binary_interval_trees.hpp"
#include "random"
#include "ranges"

TEST(IntervalTreesSuite, ComputesCorrectNodeID) {
    // 64 bit leaf
//    EXPECT_EQ(calculateNodeID(bitset<64>().set(), 64), );
    uint64_t expectedRes1 = 1;
    uint64_t expectedRes2 = ULLONG_MAX-1;
    __uint128_t actualRes = binary_interval_trees::calculateNodeID(ULLONG_MAX, 64);
    EXPECT_EQ(expectedRes1, (uint64_t)(actualRes >> 64));
    EXPECT_EQ(expectedRes2, (uint64_t)(actualRes));

    // Leaves (3rd layer of tree)
    EXPECT_EQ(binary_interval_trees::calculateNodeID(0, 3), 7);
    EXPECT_EQ(binary_interval_trees::calculateNodeID(7, 3), 14);

    // Intermediate nodes
    EXPECT_EQ(binary_interval_trees::calculateNodeID(0, 2), 3); // 2 significant bits as it is one layer higher (2nd level)
    EXPECT_EQ(binary_interval_trees::calculateNodeID(2, 2), 5);
    EXPECT_EQ(binary_interval_trees::calculateNodeID(3, 2), 6);
    EXPECT_EQ(binary_interval_trees::calculateNodeID(1, 2), 4);

    EXPECT_EQ(binary_interval_trees::calculateNodeID(0, 1), 1); // 1 significant bit as another layer higher (1st level)
    EXPECT_EQ(binary_interval_trees::calculateNodeID(1, 1), 2);

    // Root (0th layer of tree)
    EXPECT_EQ(binary_interval_trees::calculateNodeID(0, 0), 0); // 0 significant bits as it is the root node, this node returns 0 as value
}

TEST(IntervalTreesSuite, ComputesCorrectCoverageSet) {
    struct testInstance {
        int64_t v;
        int8_t sBits;
        std::vector<__uint128_t> expectedRes;
    };

    testInstance tests[] = {
        {
            0, 3, {0, 1, 3, 7}
        },
        {
            7, 3, {0, 2, 6, 14}
        },
        {
            4, 3, {11, 5, 2, 0},
        },
        {
            3, 3, {10, 4, 1, 0},
        }
    };
    for (auto const &t : tests) {
        // EXPECT_THAT(binary_interval_trees::calculateCoverageSetForValue(t.v, t.sBits), testing::UnorderedElementsAreArray(t.expectedRes));
        auto res = binary_interval_trees::calculateCoverageSetForValueArray(t.v, t.sBits);
        std::vector<__uint128_t> vec;
        vec.reserve(t.sBits + 1);
        std::copy_n(res.begin(), t.sBits + 1, std::back_inserter(vec));
        EXPECT_THAT(vec, testing::UnorderedElementsAreArray(t.expectedRes));
    }
}

TEST(IntervalTreesSuite, CalculatesCorrectRangeLeafNodes) {
    struct test {
        binary_interval_trees::range<uint64_t> expectedRange;
        uint64_t startNode;
        int8_t sBits, bitsToAdd;
    };

    test tests[] = {
            {
                {0, 7}, 0, 3, 3
            },
            {
                {0, 3}, 0, 3, 2
            },
            {
                {0, 1}, 0, 3, 1
            },
            {
                {2, 3}, 1, 3, 1
            },
            {
                {4, 7}, 1, 3, 2
            },
            {
                {ULLONG_MAX-1, ULLONG_MAX}, ULLONG_MAX, 64, 1
            },
    };
    for (auto const &t : tests) {
        binary_interval_trees::range res = binary_interval_trees::leafNodesAtEndOfPath(t.startNode, t.sBits, t.bitsToAdd);
        EXPECT_EQ(res.max, t.expectedRange.max);
        EXPECT_EQ(res.min, t.expectedRange.min);
    }
}

TEST(IntervalTreesSuite, CalculatesCorrectMinimumCoverageSet) {
    struct test {
        binary_interval_trees::range<uint64_t> range;
        int8_t sBits;
        std::vector<__uint128_t> expectedMCS;
    };

    test tests[] = {
            {
                {0, 7}, 3, {0}
            },
            {
                {1, 4}, 3, {8, 4, 11}
            },
            {
                {4, 5}, 3, {5}
            },
            {
                {4, 6}, 3, {5, 13}
            },
            {
                {ULLONG_MAX, ULLONG_MAX}, 64, {binary_interval_trees::calculateNodeID(ULLONG_MAX, 64)}
            },
            {
                // The center left and right side leaves, cover themselves
                {ULLONG_MAX/2, ULLONG_MAX/2+1}, 64, {binary_interval_trees::calculateNodeID(ULLONG_MAX/2, 64), binary_interval_trees::calculateNodeID(ULLONG_MAX/2+1, 64)}
            },
            {
                // The range covering the four center nodes in the tree
                {ULLONG_MAX/2-1, ULLONG_MAX/2+2}, 64, {binary_interval_trees::calculateNodeID(((ULLONG_MAX/2)-1) >> 1, 63), binary_interval_trees::calculateNodeID(((ULLONG_MAX/2)+2) >> 1, 63)}
            }
    };
    for (auto const &t : tests) {
        std::vector<__uint128_t> MCS = binary_interval_trees::calculateMinimumCoverageSetForRange(t.range, t.sBits);
        // std::vector<__uint128_t> MCS = binary_interval_trees::calculateMinimumCoverageSetForRangeBottomUp(t.range, t.sBits);
        EXPECT_THAT(MCS, testing::UnorderedElementsAreArray(t.expectedMCS));
    }
}

TEST(IntervalTreesSuite, NodeLeafCoverageDoesntOverflow) {
    // Tree should range from 0 to the max uint64 value
    binary_interval_trees::range leafRange = binary_interval_trees::leafNodesAtEndOfPath(0, 64, 64);
    ASSERT_EQ(leafRange.min, 0);
    ASSERT_EQ(leafRange.max, ULLONG_MAX);
}

binary_interval_trees::range<uint64_t> generateRange(uint64_t max) {
    std::random_device rd;  // Seed for randomness
    std::mt19937_64 gen(rd());  // 64-bit Mersenne Twister RNG
    std::uniform_int_distribution<uint64_t> minDist(0, max/2);
    std::uniform_int_distribution<uint64_t> maxDist(max/2+1, max);

    return {minDist(gen), maxDist(gen)};
};

// This test tests whether the two different MCS algorithms produce the same MCS sets for the same ranges
TEST(IntervalTreesSuite, MCSAlgorithmsProduceSameOutput) {
    uint64_t testCountPerBitSize = 100;
    binary_interval_trees::range<uint64_t> r{};
    for (uint64_t b = 2; b < 65; ++b) {
        fprintf(stdout, "Comparing MCS sets for %llu bits\n", b);
        fflush(stdout);
        uint64_t m = ((uint64_t)1 << b)-1;
        if (b == 64) m = ULLONG_MAX;
        for (int i = 0; i < testCountPerBitSize; ++i) {
            r = generateRange(m);
            auto MCS1 = calculateMinimumCoverageSetForRange(r, b);
            auto MCS2 = calculateMinimumCoverageSetForRangeBottomUp(r, b);
            ASSERT_THAT(MCS1, testing::UnorderedElementsAreArray(MCS2));
        }
    }
}