FetchContent_Declare(
        highwayhash
        GIT_REPOSITORY   git@github.com:google/highwayhash.git
        GIT_TAG          master
)

FetchContent_MakeAvailable(highwayhash)

target_link_libraries(${LIB_NAME} PRIVATE highwayhash)

target_sources(${LIB_NAME} PRIVATE
        highwayhash.cpp
        siphash.cpp
        MurmurHash3.cpp
)