#ifndef BF_EDS_NC_INIT_ORE_PARAMS_HPP
#define BF_EDS_NC_INIT_ORE_PARAMS_HPP

#include "ore.h"
#include "ore_blk.h"
#include "binary_interval_trees/binary_interval_trees.hpp"

namespace ORE_benchmarking {
    binary_interval_trees::range<ore_ciphertext> OREEncrypt(binary_interval_trees::range<uint64_t> r) {
        ore_params params;
        ore_secret_key sk;
        init_ore_params(params, 64, 128);
        ore_setup(sk, params);

        ore_ciphertext ctxt1, ctxt2;
        init_ore_ciphertext(ctxt1, params);
        init_ore_ciphertext(ctxt2, params);

        ore_encrypt_ui(ctxt1, sk, r.min);
        ore_encrypt_ui(ctxt2, sk, r.max);

        return {ctxt1[0], ctxt2[0]};
    }

    binary_interval_trees::range<ore_blk_ciphertext> OREBlkEncrypt(binary_interval_trees::range<uint64_t> r) {
        ore_blk_params params;
        ore_blk_secret_key sk;
        init_ore_blk_params(params, 64, 16);
        ore_blk_setup(sk, params);

        ore_blk_ciphertext ctxt1, ctxt2;
        init_ore_blk_ciphertext(ctxt1, params);
        init_ore_blk_ciphertext(ctxt2, params);

        ore_blk_encrypt_ui(ctxt1, sk, r.min);
        ore_blk_encrypt_ui(ctxt2, sk, r.max);

        return {ctxt1[0], ctxt2[0]};
    }

}

#endif //BF_EDS_NC_INIT_ORE_PARAMS_HPP