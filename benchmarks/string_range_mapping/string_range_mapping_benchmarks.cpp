/**
* This file contains benchmarks related to mapping strings to integer ranges for varying values of m and b.
*/

#include "benchmark/benchmark.h"
#include "nlohmann/json.hpp"
#include "fstream"
#include "string"

#include "query_manager.hpp"

template<int delta>
void BM_StringRangeMapping_Accuracy(benchmark::State& state) {
    using json = nlohmann::json;

    // Load the reddit strings corpus, this list of strings is already sorted in ascending order
    // std::ifstream f("/Users/thijsheijden/Developer/university/Thesis/code/BF-EDS-NC/benchmarks/string_range_mapping/reddit_body.json");
    std::ifstream f("/Users/thijsheijden/Developer/university/Thesis/code/BF-EDS-NC/benchmarks/string_range_mapping/reddit_author.json");
    json data = json::parse(f);

    // Move to vector of strings
    std::vector<std::string> strings;
    data.at("strings").get_to(strings);

    // Add strings to a map and keep track of their index in the original list
    std::map<std::string, int> string_index_map{};
    for (int i = 0; i < strings.size(); ++i) {
        string_index_map[strings[i]] = i;
    }

    // Create vector for integers
    std::vector<std::pair<std::string, uint64_t>> numeric_values;
//    std::vector<uint64_t> numeric_values;
    numeric_values.resize(strings.size()); // Resize to be the same size as strings vector

    double error_count = 0;
    int total_index_delta = 0;
    for (auto _ : state) {
        // Go through the strings in the corpus and map each to an integer
        for (int i = 0; i < strings.size(); ++i) {
            numeric_values[i] = {strings[i], BF_EDS_NC::mapStringToUint64(strings[i], state.range(0), state.range(1))};
//            numeric_values[i] = BF_EDS_NC::QueryManager::mapStringToUint64(strings[i], state.range(0), state.range(1));
        }

        // Sort the numerical values vector
        std::sort(numeric_values.begin(), numeric_values.end(), [](auto &left, auto &right) {
            return left.second < right.second;
        });

        // Go through the numerical values vector and count the number of errors based on the numerical computed index and
        // the actual index the string had in the original lexicographically sorted list
        for (int i = 0; i < numeric_values.size(); ++i) {
            auto acceptable_min = string_index_map[numeric_values[i].first] - delta;
            auto acceptable_max = string_index_map[numeric_values[i].first] + delta;
            if (i < acceptable_min || i > acceptable_max) {
                error_count++;
            }

            // Calculate the absolute delta between string index and numeric value index
            total_index_delta += abs(string_index_map[numeric_values[i].first] - i);
        }

        // Go through the numerical vector and check whether the value at each index is >= to all values before it and
        // <= all values following it. If this is not the case then increment the error count by one.
//        for (int i = 0; i < numeric_values.size(); ++i) {
//            auto v = numeric_values[i];
//            bool broke = false;
//
//            // Check all preceding values
//            for (int j = 0; j < i; ++j) {
//                if (v < numeric_values[j]) {
//                    error_count++;
//                    broke = true;
//                    break;
//                }
//            }
//            if (broke) continue;
//
//            // Check all following values
//            for (int j = i; j < numeric_values.size(); ++j) {
//                if (v > numeric_values[j]) {
//                    error_count++;
//                    break;
//                }
//            }
//        }
    }

    // Calculate accuracy and add to custom user counters
    state.counters["m"] = state.range(0);
    state.counters["b"] = state.range(1);
    state.counters["error_count"] = error_count;
    state.counters["accuracy"] = (double)1 - (error_count / (double)strings.size());
    state.counters["error_rate"] = (error_count / (double)strings.size());
    state.counters["mean_index_delta"] = (double)total_index_delta / (double)numeric_values.size();
}

bool will_uint64_pow_overflow(uint64_t base, uint64_t exponent) {
    if (exponent == 0) return false; // base^0 = 1
    if (base == 0) return false;     // 0^exponent = 0 for exponent > 0

    uint64_t result = 1;
    for (uint64_t i = 0; i < exponent; ++i) {
        if (result > ULLONG_MAX / base) {
            return true; // would overflow on next multiply
        }
        result *= base;
    }
    return false;
}

bool will_uint64_mul_overflow(uint64_t a, uint64_t b) {
    if (a == 0 || b == 0) return false;
    return a > ULLONG_MAX / b;
}

// Determines whether the maximum numerical value
bool withinUint64Limit(uint64_t m, uint64_t b) {
    uint64_t sum = 0;
    for (int i = 0; i < m; ++i) {
        // Check whether pow will overflow
        if (will_uint64_pow_overflow(b, m-i)) return false;
        auto exp = static_cast<uint64_t>(pow(b, m-i));

        // Check whether multiplication will overflow
        if (will_uint64_mul_overflow(25, exp)) return false;

        // Determine whether multiplication will overflow
        sum += 25ull * exp;
    }

    return true;
}

static void CustomArguments(benchmark::internal::Benchmark* bench) {
    for (int m = 4; m <= 15; m += 1) {
        for (int b = 2; b <= 64; b += 2) {
            if (withinUint64Limit(m, b)) {
                bench->Args({m, b});
            }
        }
    }
}

// BENCHMARK(BM_StringRangeMapping_Accuracy)->Iterations(1)->Apply(CustomArguments);
BENCHMARK(BM_StringRangeMapping_Accuracy<0>)->Iterations(1)->Args({12, 30});
BENCHMARK(BM_StringRangeMapping_Accuracy<1>)->Iterations(1)->Args({12, 30});
BENCHMARK(BM_StringRangeMapping_Accuracy<2>)->Iterations(1)->Args({12, 30});
BENCHMARK(BM_StringRangeMapping_Accuracy<4>)->Iterations(1)->Args({12, 30});
BENCHMARK(BM_StringRangeMapping_Accuracy<8>)->Iterations(1)->Args({12, 30});
BENCHMARK(BM_StringRangeMapping_Accuracy<16>)->Iterations(1)->Args({12, 30});

// Benchmark which checks for which combination of m & b accuracy is guaranteed
void BM_StringRangeMapping_GuaranteesAccuracy(benchmark::State& state) {
    for (auto _ : state) {
        // Determine whether the string 'a + (m-1)*z' comes before 'b' (guarantees accuracy)
        std::string a = "a" + std::string(state.range(0) - 1, 'z');
        std::string b = "b";
        if (BF_EDS_NC::mapStringToUint64(a, state.range(0), state.range(1)) <
            BF_EDS_NC::mapStringToUint64(b, state.range(0), state.range(1))) {
            state.counters["guarantees_accuracy"] = true;
        }
    }
}
BENCHMARK(BM_StringRangeMapping_GuaranteesAccuracy)->Iterations(1)->Apply(CustomArguments);