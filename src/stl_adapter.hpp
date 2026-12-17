#pragma once

#include "paged_arena.hpp"

#include <stdexcept>
#include <type_traits>

namespace mmap_test {

template<typename T>
class AllocAdapter {
  PagedArena* pool_;
public:
  using value_type = T;
  using propagate_on_container_swap = std::true_type;
  using propagate_on_container_assignment = std::true_type;
  using propagate_on_container_copy_assignment = std::true_type;
  using propagate_on_container_move_assignment = std::true_type;

  AllocAdapter select_on_container_copy_construction() {
    return AllocAdapter{*this};
  }

  AllocAdapter() = default;

  AllocAdapter(PagedArena& poolobj) : pool_{std::addressof(poolobj)} {}

  template<typename U>
  AllocAdapter(const AllocAdapter<U>& other) : pool_{other.GetPool()} {}

  PagedArena* GetPool() const noexcept {
    return pool_;
  }

  T* allocate(std::size_t cnt) {
    T* out = static_cast<T*>(pool_->Request(cnt * sizeof(T)));
    if (out == nullptr) {
      throw std::bad_alloc{};
    }
    return out;
  }

  void deallocate(T* ptr, std::size_t cnt) { (void)ptr; (void)cnt; }

  friend bool operator==(
    const AllocAdapter&, const AllocAdapter&) noexcept {
    return true;
  }

  friend bool operator!=(
    const AllocAdapter&, const AllocAdapter&) noexcept {
    return false;
  }
};
} // namespace mmap_test
