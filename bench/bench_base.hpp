#pragma once

#include <benchmark/benchmark.h>

#include <paged_arena.hpp>

namespace my_bench_base {

mmap_test::PagedArena* GetArena(bool is_huge);

class BaseFixture {
public:
  static void SetUp(::benchmark::State& state);

  static void TearDown();
};
} // namespace my_bench_base
