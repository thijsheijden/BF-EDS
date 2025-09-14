#include "benchmark/benchmark.h"
#include "openssl/rand.h"

#include "hash_functions/hash_functions.hpp"
#include "hash_functions/SHA256.hpp"
#include "hash_functions/Blake3.hpp"
#include "hash_functions/AES.hpp"
#include "hash_functions/highwayhash.hpp"
#include "hash_functions/siphash.hpp"
#include "hash_functions/MurmurHash3.h"

template<hash_functions::hash_func_signature H, int KS> void BM_HashFunctions_HashesKey(benchmark::State& state) {
    std::array<uint64_t, 1> hashes{};
    std::array<uint8_t, 32> k1{};
    RAND_bytes(k1.data(), 32);
    std::array<uint8_t, KS> key{};
    RAND_bytes(key.data(), KS);
    hash_functions::hfInput in = {key.data(), KS, 1, k1.data(), 32};

    for (auto _ : state) {
        H(in, hashes.data());
    }
}

BENCHMARK(BM_HashFunctions_HashesKey<hash_functions::SHA256, 32>)->Iterations(10000);
BENCHMARK(BM_HashFunctions_HashesKey<hash_functions::SHA256, 64>)->Iterations(10000);
BENCHMARK(BM_HashFunctions_HashesKey<hash_functions::SHA256, 128>)->Iterations(10000);
BENCHMARK(BM_HashFunctions_HashesKey<hash_functions::SHA256, 256>)->Iterations(10000);
BENCHMARK(BM_HashFunctions_HashesKey<hash_functions::SHA256, 512>)->Iterations(10000);
BENCHMARK(BM_HashFunctions_HashesKey<hash_functions::Blake3, 32>)->Iterations(10000);
BENCHMARK(BM_HashFunctions_HashesKey<hash_functions::Blake3, 64>)->Iterations(10000);
BENCHMARK(BM_HashFunctions_HashesKey<hash_functions::Blake3, 128>)->Iterations(10000);
BENCHMARK(BM_HashFunctions_HashesKey<hash_functions::Blake3, 256>)->Iterations(10000);
BENCHMARK(BM_HashFunctions_HashesKey<hash_functions::Blake3, 512>)->Iterations(10000);
BENCHMARK(BM_HashFunctions_HashesKey<hash_functions::AES256, 32>)->Iterations(10000);
BENCHMARK(BM_HashFunctions_HashesKey<hash_functions::AES256, 64>)->Iterations(10000);
BENCHMARK(BM_HashFunctions_HashesKey<hash_functions::AES256, 128>)->Iterations(10000);
BENCHMARK(BM_HashFunctions_HashesKey<hash_functions::AES256, 256>)->Iterations(10000);
BENCHMARK(BM_HashFunctions_HashesKey<hash_functions::AES256, 512>)->Iterations(10000);
BENCHMARK(BM_HashFunctions_HashesKey<hash_functions::AES128, 32>)->Iterations(10000);
BENCHMARK(BM_HashFunctions_HashesKey<hash_functions::AES128, 64>)->Iterations(10000);
BENCHMARK(BM_HashFunctions_HashesKey<hash_functions::AES128, 128>)->Iterations(10000);
BENCHMARK(BM_HashFunctions_HashesKey<hash_functions::AES128, 256>)->Iterations(10000);
BENCHMARK(BM_HashFunctions_HashesKey<hash_functions::AES128, 512>)->Iterations(10000);
BENCHMARK(BM_HashFunctions_HashesKey<hash_functions::Highwayhash, 32>)->Iterations(10000);
BENCHMARK(BM_HashFunctions_HashesKey<hash_functions::Highwayhash, 64>)->Iterations(10000);
BENCHMARK(BM_HashFunctions_HashesKey<hash_functions::Highwayhash, 128>)->Iterations(10000);
BENCHMARK(BM_HashFunctions_HashesKey<hash_functions::Highwayhash, 256>)->Iterations(10000);
BENCHMARK(BM_HashFunctions_HashesKey<hash_functions::Highwayhash, 512>)->Iterations(10000);
BENCHMARK(BM_HashFunctions_HashesKey<hash_functions::Siphash, 32>)->Iterations(10000);
BENCHMARK(BM_HashFunctions_HashesKey<hash_functions::Siphash, 64>)->Iterations(10000);
BENCHMARK(BM_HashFunctions_HashesKey<hash_functions::Siphash, 128>)->Iterations(10000);
BENCHMARK(BM_HashFunctions_HashesKey<hash_functions::Siphash, 256>)->Iterations(10000);
BENCHMARK(BM_HashFunctions_HashesKey<hash_functions::Siphash, 512>)->Iterations(10000);
BENCHMARK(BM_HashFunctions_HashesKey<Murmur3, 32>)->Iterations(10000);
BENCHMARK(BM_HashFunctions_HashesKey<Murmur3, 64>)->Iterations(10000);
BENCHMARK(BM_HashFunctions_HashesKey<Murmur3, 128>)->Iterations(10000);
BENCHMARK(BM_HashFunctions_HashesKey<Murmur3, 256>)->Iterations(10000);
BENCHMARK(BM_HashFunctions_HashesKey<Murmur3, 512>)->Iterations(10000);
