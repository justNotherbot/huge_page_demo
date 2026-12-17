#pragma once

#include <cassert>
#include <cstddef>
#include <cstdint>

#include <utility>

namespace mmap_test {

class PagedArena final {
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
  friend void swap(PagedArena& pool_a, PagedArena& pool_b) noexcept {
    std::swap(pool_a.begin_ptr_, pool_b.begin_ptr_);
    std::swap(pool_a.curr_ptr_, pool_b.curr_ptr_);
    std::swap(pool_a.cnt_allocated_, pool_b.cnt_allocated_);
    std::swap(pool_a.cnt_potential_, pool_b.cnt_potential_);
    std::swap(pool_a.init_error_, pool_b.init_error_);
  }

  PagedArena() = default;

  PagedArena(const PagedArena& other) = delete;

  PagedArena(PagedArena&& other) : 
    begin_ptr_{other.begin_ptr_}, curr_ptr_{other.curr_ptr_},
    cnt_allocated_{other.cnt_allocated_}, cnt_potential_{other.cnt_potential_},
    init_error_{other.init_error_} {}

  PagedArena& operator=(const PagedArena& other) = delete;

  PagedArena& operator=(PagedArena&& other) {
    PagedArena tmp{std::move(other)};
    swap(tmp, *this);
    return *this;
  }

  ~PagedArena() = default;

  std::size_t HeapSize() const noexcept;

  void Init(bool use_hugepages, std::size_t cnt_pages) noexcept;

  InitError GetInitError() const noexcept;

  void Warmup() noexcept;

  void* Request(std::size_t cnt_bytes) noexcept;

  void Reset() noexcept;

  void Destroy() noexcept;
};
} // namespace mmap_test
