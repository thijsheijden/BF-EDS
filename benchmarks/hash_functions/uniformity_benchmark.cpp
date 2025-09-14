#include "benchmark/benchmark.h"
#include "boost/math/distributions/chi_squared.hpp"

#include "private/seeding/range_generator_seeds.hpp"
#include "private/seeding/keys.hpp"
#include "private/BF_EDS_NC_p.hpp"

#include "hash_functions/hash_functions.hpp"
#include "hash_functions/SHA256.hpp"
#include "hash_functions/highwayhash.hpp"
#include "hash_functions/siphash.hpp"
#include "hash_functions/Blake3.hpp"
#include "hash_functions/AES.hpp"
#include "hash_functions/MurmurHash3.h"

double combine_p_values_fisher(const std::vector<double>& p_values);
double compute_chi_square_p_value(double chi_square_stat, int degrees_of_freedom);

template<typename T>
double calculate_mean(std::vector<T>& values) {
    T sum = 0;
    for (T val : values) {
        sum += val;
    }

    return (double)sum / (double)values.size();
}

template<typename T>
double calculate_stddev(std::vector<T>& values, double mean) {
    double std_dev = 0;
    for(int i = 0; i < values.size(); ++i) {
        std_dev += pow((double)values[i] - mean, 2);
    }

    return sqrt(std_dev / (double)values.size());
}

template<hash_functions::hash_func_signature H, int bucket_count>
std::pair<double, double> computeCVAndChiSquare(uint64_t seed, int insert_count, BF_EDS_NC::key& k1) {
    // Init buckets array
    std::vector<int> buckets(bucket_count);

    // Init seeded random oracle
    std::mt19937_64 gen(seed);
    std::uniform_int_distribution<uint64_t> dist(0, ULLONG_MAX);

    // Generate 100,000 random numbers using given seed
    std::array<uint64_t, 4> hashes{};
    std::array<uint8_t, 8> key{};

    for (int j = 0; j < insert_count; ++j) {
        // Generate random value and copy to key buff
        uint64_t v = dist(gen);
        memcpy(key.data(), &v, 8);

        // Hash value
        H({key.data(), 8, 1, k1.k.get(), k1.len}, hashes.data());

        // Increment bucket count at hashed index
        buckets[hashes[0] & (bucket_count - 1)] += 1;
    }

    // Compute CV
    double mean = calculate_mean<int>(buckets);
    double std_dev = calculate_stddev<int>(buckets, mean);

    // Compute Chi square
    double chi_square = 0;
    double expected_values_per_bucket = insert_count / bucket_count;
    for (int k = 0; k < bucket_count; ++k) {
        double diff = buckets[k] - expected_values_per_bucket;
        chi_square += (diff * diff) / expected_values_per_bucket;
    }

    return {std_dev / mean, chi_square};
}

template<hash_functions::hash_func_signature H, int bucket_count> void BM_HashFunctions_Uniformity(benchmark::State& state) {
    auto k1 = BF_EDS_NC::hexStringToKey(seeds::keys_64_bit[0]);
    int values_to_insert = 100 * bucket_count;

    // Keep track of test results
    std::vector<double> cv_values{};
    std::vector<double> chi_squares{};

    for (auto _ : state) {
        for (int i = 0; i < seeds::range_gen_seeds.size(); i += 2) {
            auto [cv, chi_square] = computeCVAndChiSquare<H, bucket_count>(seeds::range_gen_seeds[i], values_to_insert,
                                                                           k1);
            cv_values.push_back(cv);
            chi_squares.push_back(chi_square);
        }
    }

    // Calculate mean and stddev for CV
//    double mean_cv = calculate_mean<double>(cv_values);
//    double cv_stddev = calculate_stddev<double>(cv_values, mean_cv);
//    state.counters["mean_cv"] = mean_cv;
//    state.counters["cv_stddev"] = cv_stddev;

    // Calculate mean and stddev for chi square
    double mean_chi_square = calculate_mean<double>(chi_squares);
    double stddev_chi_square = calculate_stddev<double>(chi_squares, mean_chi_square);
    state.counters["mean_chi_square"] = mean_chi_square;
    state.counters["stddev_chi_square"] = stddev_chi_square;

    // Calculate number of non-uniform distributions
    for (auto chi_square : chi_squares) {
        boost::math::chi_squared dist(bucket_count - 1);
        double p = 1.0 - boost::math::cdf(dist, chi_square);
        if (p < 0.05) {
            state.counters["p_below_0.05"]++;
        }
    }
}

double combine_p_values_fisher(const std::vector<double>& p_values) {
    double chi_square_stat = 0.0;
    for (double p : p_values) {
        chi_square_stat += -2.0 * std::log(p);
    }

    boost::math::chi_squared dist(2 * p_values.size());
    return 1.0 - cdf(dist, chi_square_stat);
}

double compute_chi_square_p_value(double chi_square_stat, int degrees_of_freedom) {
    using boost::math::chi_squared;
    chi_squared dist(degrees_of_freedom);
    // Returns upper-tail probability (p-value)
    return 1.0 - cdf(dist, chi_square_stat);
}

//BENCHMARK(BM_HashFunctions_Uniformity<Murmur3, 1024>)->Iterations(1);
//BENCHMARK(BM_HashFunctions_Uniformity<Murmur3, 2048>)->Iterations(1);
//BENCHMARK(BM_HashFunctions_Uniformity<Murmur3, 4096>)->Iterations(1);
BENCHMARK(BM_HashFunctions_Uniformity<Murmur3, 8192>)->Iterations(1);
BENCHMARK(BM_HashFunctions_Uniformity<Murmur3, 16384>)->Iterations(1);

//BENCHMARK(BM_HashFunctions_Uniformity<hash_functions::SHA256, 1024>)->Iterations(1);
//BENCHMARK(BM_HashFunctions_Uniformity<hash_functions::SHA256, 2048>)->Iterations(1);
//BENCHMARK(BM_HashFunctions_Uniformity<hash_functions::SHA256, 4096>)->Iterations(1);
BENCHMARK(BM_HashFunctions_Uniformity<hash_functions::SHA256, 8192>)->Iterations(1);
BENCHMARK(BM_HashFunctions_Uniformity<hash_functions::SHA256, 16384>)->Iterations(1);

//BENCHMARK(BM_HashFunctions_Uniformity<hash_functions::Highwayhash, 1024>)->Iterations(1);
//BENCHMARK(BM_HashFunctions_Uniformity<hash_functions::Highwayhash, 2048>)->Iterations(1);
//BENCHMARK(BM_HashFunctions_Uniformity<hash_functions::Highwayhash, 4096>)->Iterations(1);
BENCHMARK(BM_HashFunctions_Uniformity<hash_functions::Highwayhash, 8192>)->Iterations(1);
BENCHMARK(BM_HashFunctions_Uniformity<hash_functions::Highwayhash, 16384>)->Iterations(1);

//BENCHMARK(BM_HashFunctions_Uniformity<hash_functions::Siphash, 1024>)->Iterations(1);
//BENCHMARK(BM_HashFunctions_Uniformity<hash_functions::Siphash, 2048>)->Iterations(1);
//BENCHMARK(BM_HashFunctions_Uniformity<hash_functions::Siphash, 4096>)->Iterations(1);
BENCHMARK(BM_HashFunctions_Uniformity<hash_functions::Siphash, 8192>)->Iterations(1);
BENCHMARK(BM_HashFunctions_Uniformity<hash_functions::Siphash, 16384>)->Iterations(1);

//BENCHMARK(BM_HashFunctions_Uniformity<hash_functions::Blake3, 1024>)->Iterations(1);
//BENCHMARK(BM_HashFunctions_Uniformity<hash_functions::Blake3, 2048>)->Iterations(1);
//BENCHMARK(BM_HashFunctions_Uniformity<hash_functions::Blake3, 4096>)->Iterations(1);
BENCHMARK(BM_HashFunctions_Uniformity<hash_functions::Blake3, 8192>)->Iterations(1);
BENCHMARK(BM_HashFunctions_Uniformity<hash_functions::Blake3, 16384>)->Iterations(1);

//BENCHMARK(BM_HashFunctions_Uniformity<hash_functions::AES128, 1024>)->Iterations(1);
//BENCHMARK(BM_HashFunctions_Uniformity<hash_functions::AES128, 2048>)->Iterations(1);
//BENCHMARK(BM_HashFunctions_Uniformity<hash_functions::AES128, 4096>)->Iterations(1);
BENCHMARK(BM_HashFunctions_Uniformity<hash_functions::AES128, 8192>)->Iterations(1);
BENCHMARK(BM_HashFunctions_Uniformity<hash_functions::AES128, 16384>)->Iterations(1);