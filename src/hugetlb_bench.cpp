#include "hugepage_stack_pool.hpp"
#include "stl_adapter.hpp"

#include <cstdio>
#include <unistd.h>

#include <chrono>
#include <random>
#include <set>
#include <thread>

#include <containers.hpp>

#include "test_fixture.hpp"


namespace {

constexpr std::size_t kAttempts = 5;
constexpr unsigned kAttemptDelaySec = 5;

std::size_t ret_val = 0;

double insert_sec[kAttempts];
double access_sec[kAttempts];
std::size_t insert_top;
std::size_t access_top;
} // namespace

template<typename Container>
class TreeTest {
public:
  static constexpr std::size_t kPageSize = mmap_test::HugePagePool::kPageSize;
  static constexpr std::size_t kWantedRequests = 1ULL << 23;
  static constexpr std::size_t kNodeSize = 40;

  using Value = int;

  constexpr std::size_t GetCntWantedPages() const noexcept {
    std::size_t total_bytes = kWantedRequests * kNodeSize;
    return (total_bytes / kPageSize) + bool(total_bytes % kPageSize);
  }

  template<typename T>
  void Run(T& test_context) {
    printf("About to do %ld operations.\n", kWantedRequests);
    Container st{std::less<int>{}, test_context.allocator};
    test_context.StartTime();
    for(std::size_t i = 0; i < kWantedRequests; ++i) {
      st.insert(test_context.GetRandomValue());
    }
    test_context.EndTime();
    test_context.StartTime();
    for(std::size_t i = 0; i < kWantedRequests; ++i) {
      if(st.find(test_context.GetRandomValue()) != st.end()) {
        ++ret_val;
      }
    }
    test_context.EndTime();
    test_context.Finish();
  }
};

class SequentialTest {
public:
  static constexpr std::size_t kPageSize = mmap_test::HugePagePool::kPageSize;
  static constexpr std::size_t kWantedRequests = 1ULL << 23;

  using Value = int;

  constexpr std::size_t GetCntWantedPages() const noexcept {
    std::size_t total_bytes = kWantedRequests * sizeof(Value);
    return (total_bytes / kPageSize) + bool(total_bytes % kPageSize);
  }

  template<typename T>
  void Run(T& test_context) {
    int* ptr = test_context.allocator.allocate(kWantedRequests);
    test_context.StartTime();
    for(std::size_t i = 0; i < kWantedRequests; ++i) {
      ptr[i] = test_context.GetRandomValue();
    }
    for(std::size_t i = 0; i < kWantedRequests; ++i) {
      ret_val += ptr[i];
    } 
    test_context.EndTime();
    test_context.allocator.deallocate(ptr, kWantedRequests);
  }
};

class MeasurementStorage {
public:
  void Add(double x) {
    if(insert_top == access_top) {
      insert_sec[insert_top] = x;
      ++insert_top;
    } else {
      access_sec[access_top] = x;
      ++access_top;
    }
  }
};

const char* set_measurement_names[] = {"insert time", "lookup time"};
const char* sequential_measurement_names[] = {"total time"};

int main(int argc, const char* argv[]) {
  static_assert(kAttempts != 0);

  pid_t pid = getpid();
  printf("PID is %d\n", pid);

  using test_set_type = std::set<int, std::less<int>, mmap_test::AllocAdapter<int>>;
  using test_object_type = TreeTest<test_set_type>;
  {
    mmap_test::BenchmarkRunner<test_object_type, 2, 2> 
      runner{"std::set", &set_measurement_names, kAttemptDelaySec, 3};
  }
  using test_sequential_type = SequentialTest;
  {
    mmap_test::BenchmarkRunner<SequentialTest, 1, 2>
      runner{"sequential", &sequential_measurement_names, kAttemptDelaySec, 3};
  }
  return ret_val;
}
