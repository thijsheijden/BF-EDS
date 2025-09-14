set(BENCHMARK_ENABLE_TESTING OFF CACHE BOOL "Suppressing benchmark's tests" FORCE)

FetchContent_Declare(
  googlebenchmark
  GIT_REPOSITORY    https://github.com/google/benchmark.git
  GIT_TAG           c58e6d0710581e3a08d65c349664128a8d9a2461
)
FetchContent_MakeAvailable(googlebenchmark)

FetchContent_Declare(
        nlohmann_json
        GIT_REPOSITORY  git@github.com:nlohmann/json.git
        GIT_TAG         master
)
FetchContent_MakeAvailable(nlohmann_json)

add_executable(bench_BF_EDS_NC bench.cpp
        binary_interval_trees/binary_interval_tree_benchmarks.cpp
        BF_EDS_NC/BF_EDS_NC_benchmarks.cpp
        binary_interval_trees/mcs_benchmarks.cpp
        BF_EDS_NC/false_positive_rate_benchmarks.cpp
        BF_EDS_NC/bloom_filter_type_comparison_benchmarks.cpp
        hash_functions/hash_function_benchmarks.cpp
        existing_encryption_schemes_comparison/create_token_benchmarks.cpp
        existing_encryption_schemes_comparison/query_block_benchmarks.cpp
        existing_encryption_schemes_comparison/encrypt_metadata_benchmarks.cpp
        query_manager/encrypt_bloom_filter.cpp
        query_manager/query_benchmarks.cpp
        bloom_filter/bloom_filter_insert_benchmarks.cpp
        string_range_mapping/string_range_mapping_benchmarks.cpp
        hash_functions/uniformity_benchmark.cpp
        parquet_encrypt_decrypt/parquet_aes_benchmarks.cpp
        OPE_comparison/single_ciphertext_benchmarks.cpp
        bloom_filter/sbbf_benchmarks.cpp)

target_include_directories(bench_BF_EDS_NC PRIVATE ${LIB_NAME})

# Add OPE library
add_library(ope SHARED IMPORTED)
set_target_properties(ope PROPERTIES IMPORTED_LOCATION /Users/thijsheijden/Developer/university/Thesis/code/OPE/cmake-build-release/libOPE.dylib)

# Add ORE library
add_library(ore SHARED IMPORTED)
set_target_properties(ore PROPERTIES IMPORTED_LOCATION /Users/thijsheijden/Developer/university/Thesis/code/fastore/cmake-build-release/libORE.dylib)

target_link_libraries(bench_BF_EDS_NC
        benchmark
        ${LIB_NAME}
        ope
        ore
        nlohmann_json
)

# Add additional header directories
include_directories(/usr/local/include)
include_directories(/Users/thijsheijden/Developer/university/Thesis/code/fastore/include)