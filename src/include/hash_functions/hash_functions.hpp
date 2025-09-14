#ifndef BF_EDS_NC_HASH_FUNCTIONS_HPP
#define BF_EDS_NC_HASH_FUNCTIONS_HPP

#include "array"

namespace hash_functions {
    struct hfInput {
        uint8_t* key = nullptr;
        size_t keyLen = 0;
        int k = 0;

        // Only used by AES, Highwayhash and Siphash
        uint8_t* k1 = nullptr;
        size_t k1Len = 0;
    };

    // Hash function signature type definition
    typedef void(*hash_func_signature)(const hfInput&, uint64_t* hashes);
}

#endif //BF_EDS_NC_HASH_FUNCTIONS_HPP
