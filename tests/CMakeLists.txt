FetchContent_Declare(
  googletest
  GIT_REPOSITORY https://github.com/google/googletest.git
  GIT_TAG b514bdc898e2951020cbdca1304b75f5950d1f59
)

FetchContent_MakeAvailable(googletest)
set(gtest_disable_pthreads=ON)

add_executable(test_BF_EDS_NC
        test.cpp
        binary_interval_trees/binary_interval_tree_tests.cpp
        binary_interval_trees/range_overlap_tests.cpp
        bloom_filters/bloom_filter_tests.cpp
        range_generator/range_generator_tests.cpp
        bloom_filters/blocked_bloom_filter_tests.cpp
        query_manager/map_to_uint64_tests.cpp
        query_manager/query_string_ranges_tests.cpp
        query_manager/query_int64_ranges_tests.cpp
        bloom_filters/parquet_blocked_bloom_filter_tests.cpp
        query_manager/aes_encrypt_bloom_filter.cpp
        query_manager/parquet_bloom_filter.cpp
        query_manager/query_tests.cpp
)

target_link_libraries(test_BF_EDS_NC
    gtest
    gmock
    ${LIB_NAME}
)
target_include_directories(test_BF_EDS_NC PRIVATE ${LIB_NAME})

add_test(
  NAME tests
  COMMAND test_BF_EDS_NC
)
