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

#add_subdirectory(tests)
add_executable(hugetlb_bench src/hugetlb_bench.cpp src/hugepage_stack_pool.cpp)

target_include_directories(hugetlb_bench PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/libs/set_map)

if(CMAKE_BUILD_TYPE STREQUAL "Release")
    target_compile_options(hugetlb_bench PRIVATE -flto)
    target_link_options(hugetlb_bench PRIVATE -flto)
endif()

message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")
message(STATUS "C++ compiler: ${CMAKE_CXX_COMPILER}")
message(STATUS "C++ flags: ${CMAKE_CXX_FLAGS}")
message(STATUS "C++ flags (Release): ${CMAKE_CXX_FLAGS_RELEASE}")