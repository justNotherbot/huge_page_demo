#include <cstdio>

#include <chrono>

#include "hugepage_stack_pool.hpp"

int main(int argc, const char* argv[]) {
  const std::size_t cnt_regular_pages_test = 1ULL << 20;
  const std::size_t page_size = 1ULL << 12;
  const std::size_t cnt_act_bytes = page_size * cnt_regular_pages_test;
  mmap_test::HugePagePool pool;
  if(argc > 1) {
    pool.Init(false, cnt_regular_pages_test);
  } else {
    pool.Init(true, cnt_regular_pages_test);
  }
  auto err = pool.GetInitError();
  switch (err)
  {
  case mmap_test::HugePagePool::InitError::kMmapFail:
    std::fprintf(stderr, "Failed to mmap\n");
    return (int)err;
  case mmap_test::HugePagePool::InitError::kUnableHugePage:
    std::fprintf(stderr, "Huge pages not supported\n");
    return (int)err;
  default:
    break;
  }
  pool.Warmup();
  int* data = (int*)pool.Request(cnt_act_bytes);
  assert(data != nullptr);
  const std::size_t buck_size_int = page_size / sizeof(int);
  int num = 0;
  auto tp1 = std::chrono::high_resolution_clock::now();
  for(std::size_t offset = 0; offset < buck_size_int; ++offset) {
    for(std::size_t addr = offset; addr < cnt_act_bytes / sizeof(int); addr += buck_size_int) {
      num ^= data[addr];
    }
  }
  auto tp2 = std::chrono::high_resolution_clock::now();
  double duration_milis = 
    std::chrono::duration_cast<std::chrono::milliseconds>(tp2 - tp1).count();
  std::printf("Iteration: %f milliseconds elapsed.\n", duration_milis);
  pool.Destroy();
  return 0;
}
