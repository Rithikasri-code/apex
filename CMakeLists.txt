cmake_minimum_required(VERSION 3.20)
project(apex VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Optimization and warning flags
if(MSVC)
    add_compile_options(/W4 /O2 /permissive- /Zc:__cplusplus)
else()
    add_compile_options(-Wall -Wextra -Wpedantic -O3 -march=native)
endif()

# Include directories
include_directories(include)

# Apex Library (Header-only with interface target)
add_library(apex_core INTERFACE)
target_include_directories(apex_core INTERFACE include)

# Main Executable Demo
add_executable(apex src/main.cpp)
target_link_libraries(apex PRIVATE apex_core)

# Automated Unit Tests
add_executable(test_matching tests/test_matching_engine.cpp)
target_link_libraries(test_matching PRIVATE apex_core)

# Performance Benchmark
add_executable(bench_engine benchmarks/benchmark_engine.cpp)
target_link_libraries(bench_engine PRIVATE apex_core)

# Enable CTest
enable_testing()
add_test(NAME MatchingEngineTest COMMAND test_matching)
