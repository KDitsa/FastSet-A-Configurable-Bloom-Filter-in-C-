cmake_minimum_required(VERSION 3.16)

project(FastSet LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(bloom_filter
    src/bloom_filter.cpp
)

target_include_directories(bloom_filter
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include
)

add_executable(fastset
    src/main.cpp
)

target_link_libraries(fastset
    PRIVATE bloom_filter
)

add_executable(test_bloom
    tests/test_bloom.cpp
)

target_link_libraries(test_bloom
    PRIVATE bloom_filter
)

add_executable(benchmark
    benchmarks/benchmark.cpp
)

target_link_libraries(benchmark
    PRIVATE bloom_filter
)

enable_testing()

add_test(
    NAME BloomFilterTests
    COMMAND test_bloom
)