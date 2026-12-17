#include "paged_arena.hpp"

#include <sys/mman.h>

namespace mmap_test {

std::size_t PagedArena::HeapSize() const noexcept {
  return cnt_allocated_;
}

void PagedArena::Init(bool use_hugepages, std::size_t cnt_pages) noexcept {
  std::size_t cnt_bytes_requested = cnt_pages * kPageSize;
  void* ptr = mmap(nullptr, cnt_pages * kPageSize, PROT_READ | PROT_WRITE, 
    MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
  if(ptr == MAP_FAILED) {
    init_error_ = InitError::kMmapFail;
    return;
  }
  if(use_hugepages) {
    int madv_reply = madvise(ptr, cnt_bytes_requested, MADV_HUGEPAGE);
    if(madv_reply) {
      init_error_ = InitError::kUnableHugePage;
      return;
    }
  }
  begin_ptr_ = (std::byte*)ptr;
  curr_ptr_ = begin_ptr_;
  cnt_potential_ = cnt_bytes_requested;
  init_error_ = InitError::kSuccess;
}

PagedArena::InitError PagedArena::GetInitError() const noexcept {
  return init_error_;
}

void PagedArena::Warmup() noexcept {
  if(init_error_ != InitError::kSuccess) {
    return;
  }

  for(std::size_t i = 0; i < cnt_potential_; i += kPageSize) {
    begin_ptr_[i] = (std::byte)0;
  }
  cnt_allocated_ = cnt_potential_;
}

void* PagedArena::Request(std::size_t cnt_bytes) noexcept {
  if(cnt_allocated_ != cnt_potential_ || 
    begin_ptr_ == nullptr || curr_ptr_ == nullptr) {
    return nullptr;
  }
  
  std::size_t cnt_handed = curr_ptr_ - begin_ptr_;
  assert(cnt_allocated_ >= cnt_handed);
  std::size_t cnt_remaining = cnt_allocated_ - cnt_handed;
  if(cnt_remaining < cnt_bytes) {
    return nullptr;
  }
  std::byte* ret = curr_ptr_;
  curr_ptr_ += cnt_bytes;
  return ret;
}

void PagedArena::Reset() noexcept {
  curr_ptr_ = begin_ptr_;
}

void PagedArena::Destroy() noexcept {
  munmap(begin_ptr_, cnt_potential_);
}
} // namespace mmap_test