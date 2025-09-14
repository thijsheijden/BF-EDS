cmake_minimum_required(VERSION 3.13)
project(BF_EDS_NC)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if (NOT CMAKE_BUILD_TYPE)
  message(STATUS "No build type provided, defaulting to release")
  set(CMAKE_BUILD_TYPE "RELEASE")

  set(CMAKE_CXX_FLAGS "-Wall -Wextra")
  set(CMAKE_CXX_FLAGS_DEBUG "-g")
  set(CMAKE_CXX_FLAGS_RELEASE "-O3")
endif()

option(BUILD_TESTS "Build tests" ON)
option(BUILD_BENCH "Build benchmarks" ON)
option(BUILD_STATIC "Build static library instead of shared" OFF)

if (BUILD_STATIC)
  set(LIB_NAME BF_EDS_NC_static)
  set(LIB_TYPE STATIC)
else()
  set(LIB_NAME BF_EDS_NC)
  set(LIB_TYPE SHARED)
endif()

include(FetchContent)

# can we lower this without breaking bench / test
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# include header files for brew installed libraries
include_directories(/opt/homebrew/include)
include_directories(/usr/local/include)

add_subdirectory(src)
add_subdirectory(test_data/modify_iceberg_manifest_entries)

if (BUILD_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif()

if (BUILD_BENCH)
  add_subdirectory(benchmarks)
endif()

# Install rules
include(GNUInstallDirs)
set(EXPORT_NAME ${LIB_NAME}Targets)

install(TARGETS ${LIB_NAME}
        EXPORT ${EXPORT_NAME}
        LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
        ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
        INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/${LIB_NAME}
        PUBLIC_HEADER DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/${LIB_NAME}
)

install(DIRECTORY src/include
        DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/${LIB_NAME}
)

install(EXPORT ${EXPORT_NAME}
        FILE BF_EDS_NCConfig.cmake
        NAMESPACE BF_EDS_NC::
        DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/BF_EDS_NC
)