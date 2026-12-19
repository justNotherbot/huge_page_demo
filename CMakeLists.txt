cmake_minimum_required(VERSION 3.13)
project(hugepage_arena_benchmarks CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

add_compile_options(
    -Wall
    -Wextra
    -Wpedantic
    -march=native
    -g
)

add_library(allocator_lib src/paged_arena.cpp)

add_executable(hugetlb_bench bench/bench.cpp bench/bench_base.cpp)

target_include_directories(hugetlb_bench PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/libs/set_map/src)
target_include_directories(hugetlb_bench PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src/)

if(CMAKE_BUILD_TYPE STREQUAL "Release")
    target_compile_options(hugetlb_bench PRIVATE -flto)
    target_link_options(hugetlb_bench PRIVATE -flto)
endif()

include(FetchContent)

set(BENCHMARK_ENABLE_TESTING     OFF CACHE BOOL "" FORCE)
set(BENCHMARK_ENABLE_GTEST_TESTS OFF CACHE BOOL "" FORCE)
set(BENCHMARK_ENABLE_INSTALL   OFF CACHE BOOL "" FORCE)
set(BENCHMARK_ENABLE_WERROR    OFF CACHE BOOL "" FORCE)
set(BENCHMARK_ENABLE_LIBPFM ON CACHE BOOL "" FORCE)

FetchContent_Declare(
  benchmark
  GIT_REPOSITORY https://github.com/google/benchmark.git
  GIT_TAG        v1.10.0
  GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(benchmark)

target_link_libraries(hugetlb_bench PRIVATE allocator_lib benchmark::benchmark)

message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")
message(STATUS "C++ compiler: ${CMAKE_CXX_COMPILER}")
message(STATUS "C++ flags: ${CMAKE_CXX_FLAGS}")
message(STATUS "C++ flags (Release): ${CMAKE_CXX_FLAGS_RELEASE}")