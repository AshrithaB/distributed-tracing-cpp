cmake_minimum_required(VERSION 3.20)
project(DistributedTracing VERSION 0.1.0 LANGUAGES CXX)

# Set C++ standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Build options
option(BUILD_TESTS "Build unit tests" ON)
option(BUILD_EXAMPLES "Build example services" ON)

# Include custom CMake modules
list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")

# Include compiler warnings
include(cmake/CompilerWarnings.cmake)

# Find dependencies
find_package(Threads REQUIRED)
find_package(Protobuf REQUIRED)

# Try to find gRPC
find_package(PkgConfig REQUIRED)
pkg_check_modules(GRPC REQUIRED grpc++)

# Find Cassandra driver (we installed it to /usr/local)
find_library(CASSANDRA_LIBRARY NAMES cassandra PATHS /usr/local/lib /usr/local/lib/aarch64-linux-gnu /usr/lib/aarch64-linux-gnu)
find_path(CASSANDRA_INCLUDE_DIR NAMES cassandra.h PATHS /usr/local/include /usr/include)

if(NOT CASSANDRA_LIBRARY OR NOT CASSANDRA_INCLUDE_DIR)
    message(FATAL_ERROR "Cassandra C/C++ driver not found")
endif()

set(CASSANDRA_LIBRARIES ${CASSANDRA_LIBRARY})
set(CASSANDRA_INCLUDE_DIRS ${CASSANDRA_INCLUDE_DIR})

# Find Boost
find_package(Boost REQUIRED COMPONENTS system)

# Find nlohmann-json (header-only)
find_package(nlohmann_json 3.2.0 REQUIRED)

# Google Test for testing
if(BUILD_TESTS)
    find_package(GTest REQUIRED)
    enable_testing()
endif()

# Print found dependencies
message(STATUS "Found Protobuf: ${Protobuf_VERSION}")
message(STATUS "Found gRPC++: ${GRPC_VERSION}")
message(STATUS "Found Cassandra driver: ${CASSANDRA_LIBRARY}")
message(STATUS "Found Boost: ${Boost_VERSION}")

# Global include directories
include_directories(
    ${CMAKE_CURRENT_SOURCE_DIR}/sdk/include
    ${CMAKE_CURRENT_BINARY_DIR}
)

# Subdirectories
add_subdirectory(proto)
add_subdirectory(sdk)

# Services
add_subdirectory(collector)
add_subdirectory(query-service)
# add_subdirectory(examples)

if(BUILD_TESTS)
    add_subdirectory(tests)
endif()

# Installation rules
install(DIRECTORY sdk/include/
    DESTINATION include
    FILES_MATCHING PATTERN "*.h"
)
