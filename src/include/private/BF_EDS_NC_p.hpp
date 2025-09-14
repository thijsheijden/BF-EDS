// This file contains private function definitions used internally
#ifndef BF_EDS_NC_P_HPP
#define BF_EDS_NC_P_HPP

#include "BF_EDS_NC/include/bloom_filter/bloom_filter.hpp"

namespace BF_EDS_NC {
    // Keys used for encryption of bloom filter and generating search tokens
    struct key {
        std::unique_ptr<uint8_t[]> k;
        size_t len;
    };
    key generateKey(size_t numBytes);
    std::string exportKeyAsHex(key& k);

    // Converts the given key in hex format to a key struct
    key hexStringToKey(std::string& hexKey);
}

#endif //BF_EDS_NC_P_HPP