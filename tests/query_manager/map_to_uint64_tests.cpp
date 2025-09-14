#include "gtest/gtest.h"
#include "query_manager.hpp"

TEST(QueryManagerSuite, CorrectlyMapsStringRangesToUint64Ranges) {
    struct test {
        std::string s1;
        std::string s2;
    };

    BF_EDS_NC::QueryManager qm(ULLONG_MAX);

    test tests[] {
            {
                    "", ""
            },
            {
                    "a", "b"
            },
            {
                    "a", "aa"
            },
            {
                    "aa", "ab"
            },
            {
                    "ba", "bb"
            },
            {
                    "aaaaa", "b"
            },
            {
                    "aaaaa", "aaaac"
            },
            {
                    "azzzzzzzzzzz", "b"
            },
            {
                    "zzzzzzzzzzza", "zzzzzzzzzzzb"
            },
            {
                    "adam", "charly"
            },
            {
                    "strength", "test"
            },
            {
                    "daniel", "sjoerd"
            },
            {
                    "daniel", "thijs"
            },
            {
                    "azzzzzzzzzzz", "b"
            }
    };

    for (auto const t : tests) {
        auto r = qm.MapRangeToUint64Range<std::string>(binary_interval_trees::range<std::string>{t.s1, t.s2});
        EXPECT_LE(r.min, r.max);
    }
}

TEST(QueryManagerSuite, CorrectlyMapsInt64RangesToUint64Ranges) {
    struct test {
        int64_t value;
        uint64_t expectedMappedValue;
    };

    BF_EDS_NC::QueryManager qm(ULLONG_MAX);

    test tests[] = {
            {
                    LONG_LONG_MIN, 0, // Lowest int64 value should map to 0
            },
            {
                    LONG_LONG_MAX, ULLONG_MAX, // Highest int64 value should map to highest uint64 value
            },
            {
                    0, (ULLONG_MAX/2)+1, // int64 0 value should map to middle uint64 value
            },
            {
                    -100, (ULLONG_MAX/2)+1-100,
            }
    };
    for (auto const t : tests) {
        auto r = qm.MapRangeToUint64Range<int64_t>({t.value});
        ASSERT_EQ(r.min, t.expectedMappedValue);
    }
}

