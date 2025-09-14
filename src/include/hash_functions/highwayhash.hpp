#ifndef BF_EDS_NC_HIGHWAYHASH_HPP
#define BF_EDS_NC_HIGHWAYHASH_HPP

#include "hash_functions.hpp"

namespace hash_functions {
    void Highwayhash64(const hfInput& in, uint64_t* hashes);

    /**
     * For highwayhash k1 has to be 256 bits/32 bytes
     */
    void Highwayhash(const hfInput& in, uint64_t* hashes);


    /**
     * Same as Highwayhash but returns a single 64 bit hash result
     */
    uint64_t Highwayhash256(const hfInput& in);
}

#endif //BF_EDS_NC_HIGHWAYHASH_HPP
