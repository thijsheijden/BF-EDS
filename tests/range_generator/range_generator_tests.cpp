#include "gtest/gtest.h"
#include "private/range_generator.h"

TEST(RangeGeneratorSuite, GeneratesCorrectRangeRatio) {
    auto rg = range_generator::RangeGenerator<uint64_t>(0, 10000);
    rg.GenerateNRanges(1000, 0.7);
    EXPECT_EQ(rg.overlappingRanges.size(), 700);
    EXPECT_EQ(rg.nonOverlappingRanges.size(), 300);

    rg.resetVectors();
    rg.GenerateNRanges(1000, 0.11);
    EXPECT_EQ(rg.overlappingRanges.size(), 110);
    EXPECT_EQ(rg.nonOverlappingRanges.size(), 890);

    rg.resetVectors();
    rg.GenerateNRanges(1000, 0.5);
    EXPECT_EQ(rg.overlappingRanges.size(), 500);
    EXPECT_EQ(rg.nonOverlappingRanges.size(), 500);

    rg.resetVectors();
    rg.GenerateNRanges(1000, 0);
    EXPECT_EQ(rg.overlappingRanges.size(), 0);
    EXPECT_EQ(rg.nonOverlappingRanges.size(), 1000);

    rg.resetVectors();
    rg.GenerateNRanges(1000, 1);
    EXPECT_EQ(rg.overlappingRanges.size(), 1000);
    EXPECT_EQ(rg.nonOverlappingRanges.size(), 0);
}

TEST(RangeGeneratorSuite, GeneratesOverlappingAndNonOverlappingValues) {
    auto rg = range_generator::RangeGenerator<uint64_t>(0, 10000);
    rg.GenerateNRanges(10000, 0.5);

    for (auto r : rg.overlappingRanges) {
        EXPECT_TRUE(r.min <= rg.R.max && r.max >= rg.R.min);
    }

    for (auto r : rg.nonOverlappingRanges) {
        EXPECT_FALSE(r.min <= rg.R.max && r.max >= rg.R.min);
    }
}
