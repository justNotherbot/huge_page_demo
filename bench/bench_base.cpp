#include "bench_base.hpp"

#include <cstddef>
#include <iostream>

#include <unistd.h>

#include <benchmark/benchmark.h>

#include <paged_arena.hpp>

namespace {

constexpr std::size_t kMaxPagesAllocate = 86016;
mmap_test::PagedArena globl_pool_reg;
mmap_test::PagedArena globl_pool_huge;
} // namespace

namespace my_bench_base {

mmap_test::PagedArena* GetArena(bool is_huge) {
  if(is_huge) {
    return &globl_pool_huge;
  }
  return &globl_pool_reg;
}

void BaseFixture::SetUp(::benchmark::State& state) {
  if(globl_pool_reg.HeapSize() == 0 || globl_pool_huge.HeapSize() == 0) {
    std::cout << "Will allocate memory\n";
    globl_pool_huge.Init(true, kMaxPagesAllocate);
    globl_pool_reg.Init(false, kMaxPagesAllocate);
    if(
      globl_pool_huge.GetInitError() != 
      mmap_test::PagedArena::InitError::kSuccess ||
      globl_pool_reg.GetInitError() !=
      mmap_test::PagedArena::InitError::kSuccess) {
      state.SkipWithError("Failed to allocate memory");
    }
    globl_pool_huge.Warmup();
    globl_pool_reg.Warmup();
    pid_t this_pid = getpid();
    std::cout << "This process has pid " << this_pid << "\n";
    std::cout << "Press enter to continue: ";
    std::cin.get();
  }
}

void BaseFixture::TearDown() {
  globl_pool_reg.Reset();
  globl_pool_huge.Reset();
}
} // namespace my_bench_base
