#pragma once

#include <cassert>
#include <cstddef>
#include <cstdint>

namespace mmap_test {

class HugePagePool final {
public:
  enum class InitError : std::uint8_t {
    kSuccess = 0,
    kMmapFail = 1,
    kUnableHugePage = 2,
    kNotInitialized = 3
  };
  static constexpr std::size_t kPageSize = 1ULL << 12;

private:
  std::byte* begin_ptr_ = nullptr;
  std::byte* curr_ptr_ = nullptr;
  std::size_t cnt_allocated_ = 0;
  std::size_t cnt_potential_ = 0;
  InitError init_error_ = InitError::kNotInitialized;

public:
  std::size_t HeapSize() const noexcept;

  void Init(bool use_hugepages, std::size_t cnt_pages) noexcept;

  InitError GetInitError() const noexcept;

  void Warmup() noexcept;

  void* Request(std::size_t cnt_bytes) noexcept;

  void Destroy() noexcept;
};
} // namespace mmap_test
