#include "gtest/gtest.h"
#include "query_manager.hpp"
#include "hash_functions/siphash.hpp"
#include "private/range_generator.h"

TEST(QueryManagerSuite, QueriesInt64Ranges) {
    BF_EDS_NC::QueryManager qm(ULLONG_MAX);
    float falsePositiveCount = 0;

    // Generate range tests
    auto rg = range_generator::RangeGenerator<int64_t>(-100, 100);
    rg.GenerateNRanges(1000, 0.5);

    // Create EBF for this range
    auto EBF = qm.CreateEBF<bloom_filters::BASIC>(10, qm.MapRangeToUint64Range<int64_t>(rg.R));

    for (auto t : rg.overlappingRanges) {
        auto tok = qm.CreateQueryToken<bloom_filters::BASIC>(qm.MapRangeToUint64Range(t));

        bool qOverlaps = qm.Query<bloom_filters::BASIC>(tok, EBF, 10);
        if (!qOverlaps) {
            FAIL();
        }
    }

    for (auto t : rg.nonOverlappingRanges) {
        auto tok = qm.CreateQueryToken<bloom_filters::BASIC>(qm.MapRangeToUint64Range(t));

        bool qOverlaps = qm.Query<bloom_filters::BASIC>(tok, EBF, 10);
        if (qOverlaps) {
            // False positives are fine, but we want to know how often they occur
            falsePositiveCount++;
        }
    }

    float falsePositiveRatio = falsePositiveCount > 0 ? (float)falsePositiveCount/(float)rg.nonOverlappingRanges.size() : 0;
    fprintf(stdout, "Finished running %3llu testcases with negative numbers for 64 bits integers, false positive rate: %3f\n", 1000, falsePositiveRatio);
    fflush(stdout);
}