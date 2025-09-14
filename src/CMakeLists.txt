add_library(${LIB_NAME} ${LIB_TYPE}
        binary_interval_trees/binary_interval_trees.cpp
        include/private/global_counter.cpp
        query_manager/map_to_uint64.cpp
        query_manager/keys.cpp
        query_manager/create_EBF.cpp
        query_manager/create_query_token.cpp
        query_manager/query.cpp
        bloom_filter/parquet_blocked_bloom_filter.cpp
        bloom_filter/split_block_bloom_filter_no_multiply_shift_hashing.cpp
)

target_include_directories(${LIB_NAME} PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)
target_include_directories(${LIB_NAME} PRIVATE include/private)

add_subdirectory(hash_functions)
add_subdirectory(bloom_filter)

# Link libraries
target_link_libraries(${LIB_NAME}
        PUBLIC /opt/homebrew/Cellar/openssl@3/3.5.1/lib/libssl.3.dylib
        PUBLIC /opt/homebrew/Cellar/openssl@3/3.5.1/lib/libcrypto.3.dylib
        PUBLIC /opt/homebrew/lib/libblake3.0.dylib
        PUBLIC /usr/local/lib/libcryptopp.dylib
)