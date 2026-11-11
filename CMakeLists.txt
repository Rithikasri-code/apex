cmake_minimum_required(VERSION 3.20)
project(apex VERSION 1.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/W4 /O2 /permissive- /Zc:preprocessor)
else()
    add_compile_options(-Wall -Wextra -Wpedantic -O3 -march=native)
endif()

include_directories(include)

# Main CLI demo
add_executable(apex_engine src/main.cpp)

# Unit Tests
add_executable(test_matching_engine tests/test_matching_engine.cpp)
add_executable(test_fix_protocol tests/test_fix_protocol.cpp)
add_executable(test_market_data tests/test_market_data.cpp)

# Benchmarks
add_executable(benchmark_engine benchmarks/benchmark_engine.cpp)
add_executable(benchmark_fix_engine benchmarks/benchmark_fix_engine.cpp)

enable_testing()
add_test(NAME CoreMatchingTests COMMAND test_matching_engine)
add_test(NAME FixProtocolTests COMMAND test_fix_protocol)
add_test(NAME MarketDataTests COMMAND test_market_data)
