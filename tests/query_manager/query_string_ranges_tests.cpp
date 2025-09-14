#include "gtest/gtest.h"
#include "query_manager.hpp"
#include "hash_functions/siphash.hpp"

TEST(QueryManagerSuite, QueriesStringRanges) {
    struct test {
        std::string DBMin; // The min and max strings of the data block
        std::string DBMax;
        std::vector<std::string> overlappingStrings; // Strings that are within the data block range
        std::vector<std::string> nonOverlappingStrings; // Strings that are NOT within the data block range
    };

    test tests[] {
            {
                "sjoerd", "thijs", {"stefan", "stefanie", "sjors", "taco", "thijmen"}, {"sjaak", "thomas", "adam", "daniel", "charly", "tim", "zero"}
            }
    };
    BF_EDS_NC::QueryManager qm(ULLONG_MAX);

    for (auto const t : tests) {
        auto EBF = qm.CreateEBF<bloom_filters::BASIC>(10, qm.MapRangeToUint64Range<std::string>({t.DBMin, t.DBMax}));

        for (auto const s : t.overlappingStrings) {
            auto tok = qm.CreateQueryToken<bloom_filters::BASIC>(qm.MapRangeToUint64Range<std::string>({s, s}));
            if (!qm.Query<bloom_filters::BASIC>(tok, EBF, 10)) {
                FAIL();
            }
        }
        for (auto const s : t.nonOverlappingStrings) {
            auto tok = qm.CreateQueryToken<bloom_filters::BASIC>(qm.MapRangeToUint64Range<std::string>({s, s}));
            if (qm.Query<bloom_filters::BASIC>(tok, EBF, 10)) {
                FAIL();
            }
        }
    }
}