/**
 * This file contains methods that convert non-uint64 type ranges to uint64 type ranges
 */

#include "query_manager.hpp"

namespace BF_EDS_NC {
    template<>
    binary_interval_trees::range<uint64_t> QueryManager::MapRangeToUint64Range<int64_t>(binary_interval_trees::range<int64_t> r) {
        // Map negative numbers to the first half of uint64 (2^63-1)
        return {
            static_cast<uint64_t>(r.min) ^ 0x8000000000000000ULL,
            static_cast<uint64_t>(r.max) ^ 0x8000000000000000ULL,
        };
    }

    uint64_t mapStringToUint64(std::string s, uint32_t m, double b) {
        uint32_t sLen = s.length();
        if (sLen > m) sLen = m; // Limit string length
        uint64_t stringVal = 0;
        for (int i = 0; i < sLen; ++i) {
            stringVal += (s[i]-97) * static_cast<uint64_t>(pow(b, m-i)); // Offset by 95 to make the letter 'a' = 0
        }

        return stringVal;
    }

    template<>
    binary_interval_trees::range<uint64_t> QueryManager::MapRangeToUint64Range<std::string>(binary_interval_trees::range<std::string> r) {
        return {mapStringToUint64(std::move(r.min)), mapStringToUint64(std::move(r.max))};
    }
}