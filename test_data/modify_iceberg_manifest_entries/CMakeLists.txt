cmake_minimum_required(VERSION 3.5...3.29)

project(modify_iceberg_manifest_entries)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED True)

include_directories(src/include)
include_directories(/usr/local/include)

add_executable(modify_iceberg_manifest_entries
        src/main.cpp
)

# Link Avro library and our custom BF library
target_link_libraries(modify_iceberg_manifest_entries
        /usr/local/lib/libavrocpp.dylib
        /usr/local/lib/libBF_EDS_NC.dylib
)