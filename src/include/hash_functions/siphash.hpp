#ifndef BF_EDS_NC_SIPHASH_HPP
#define BF_EDS_NC_SIPHASH_HPP

#include "hash_functions.hpp"

namespace hash_functions {
    /**
     * Siphash requires a 128 bit k1
     */
    void Siphash(const hfInput& in, uint64_t* hashes);
}
#endif //BF_EDS_NC_SIPHASH_HPP
