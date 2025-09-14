#include "gtest/gtest.h"
#include "binary_interval_trees/binary_interval_trees.hpp"
#include "query_manager.hpp"

TEST(IntervalTreesSuite, OverlappingRangesSetsIntersect) {
    // Three significant bits (max value 111 = 7)
    int8_t significantBits = 3;

    // Block range is 2->5
    auto pBlockMin = binary_interval_trees::calculateCoverageSetForValue(2, significantBits);
    auto pBlockMax = binary_interval_trees::calculateCoverageSetForValue(4, significantBits);

    struct test {
        binary_interval_trees::range<uint64_t> r;
        bool shouldOverlap;
    };

    test tests[] = {
            {
                    {3, 4}, true,
            },
            {
                    {1, 4}, true,
            },
            {
                    {2, 5}, true,
            },
            {
                    {4, 7}, true,
            },
            {
                    {1, 2}, true,
            },
            {
                    {6, 7}, false,
            },
            {
                    {1, 1}, false,
            },
            {
                    {5, 6}, false,
            },
    };

    for (auto t : tests) {
    auto MCS1b = binary_interval_trees::calculateMinimumCoverageSetForRange({0, t.r.max}, significantBits);
    auto MCSAT = binary_interval_trees::calculateMinimumCoverageSetForRange({t.r.min, 7}, significantBits);

    // If the ranges overlap, both sets should intersect at one node
    int8_t intersectCount = 0;
        for (uint64_t ID1 : MCS1b) {
            for (uint64_t ID2 : pBlockMin) {
                if (ID1 == ID2) {intersectCount++;};
            }
        }
        for (uint64_t ID1 : MCSAT) {
            for (uint64_t ID2 : pBlockMax) {
                if (ID1 == ID2) {intersectCount++;};
            }
        }
        if (t.shouldOverlap) {
            ASSERT_EQ(intersectCount, 2); // Should be exactly one node intersection per set
        } else {
            ASSERT_LT(intersectCount, 2);
        }
    }
}

TEST(IntervalTreesSuite, OverlappingRangesSetsIntersectNegativeValues) {
    BF_EDS_NC::QueryManager qm(ULLONG_MAX);
    auto r = qm.MapRangeToUint64Range<int64_t>({-5, 5});

    // Block range is -5->5
    auto pBlockMin = binary_interval_trees::calculateCoverageSetForValue(r.min, 64);
    auto pBlockMax = binary_interval_trees::calculateCoverageSetForValue(r.max, 64);

    struct test {
        binary_interval_trees::range<int64_t> r;
        bool shouldOverlap;
    };

    test tests[] = {
            {
                    {3, 4}, true,
            },
            {
                    {1, 4}, true,
            },
            {
                    {2, 5}, true,
            },
            {
                    {4, 7}, true,
            },
            {
                    {1, 2}, true,
            },
            {
                    {6, 7}, false,
            },
            {
                    {-10, -7}, false,
            },
            {
                    {6, 10}, false,
            },
            {
                    {-5, -4}, true,
            },
    };

    for (auto t : tests) {
        auto tr = qm.MapRangeToUint64Range<int64_t>({t.r.min, t.r.max});
        auto MCS1b = binary_interval_trees::calculateMinimumCoverageSetForRange({0, tr.max}, 64);
        auto MCSAT = binary_interval_trees::calculateMinimumCoverageSetForRange({tr.min, ULLONG_MAX-1}, 64);

        // If the ranges overlap, both sets should intersect at one node
        int8_t intersectCount = 0;
        for (uint64_t ID1 : MCS1b) {
            for (uint64_t ID2 : pBlockMin) {
                if (ID1 == ID2) {intersectCount++;};
            }
        }
        for (uint64_t ID1 : MCSAT) {
            for (uint64_t ID2 : pBlockMax) {
                if (ID1 == ID2) {intersectCount++;};
            }
        }
        if (t.shouldOverlap) {
            ASSERT_GE(intersectCount, 2); // Should be exactly one node intersection per set
        } else if (intersectCount >= 2 && !t.shouldOverlap) {
            ASSERT_LT(intersectCount, 2);
        }
    }
}