#include <functional>
#include <iostream>
#include <set>
#include <type_traits>
#include <unordered_set>
#include <vector>

#include <unistd.h>

#include <benchmark/benchmark.h>

#include <containers.hpp>
#include <paged_arena.hpp>
#include <stl_adapter.hpp>

#include "random_gen.hpp"

namespace {

constexpr std::size_t kMaxPagesAllocate = 86016;
mmap_test::PagedArena globl_pool_reg;
mmap_test::PagedArena globl_pool_huge;
} // namespace

class BaseFixture {
public:
  static void SetUp(::benchmark::State& state) {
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
      std::cout << "Press any key to continue: ";
      std::cin.get();
    }
  }

  static void TearDown() {
    globl_pool_reg.Reset();
    globl_pool_huge.Reset();
  }
};

template<my_rand::requirements::RandomGenerator Generator>
class FixtureWithRandom {
  Generator generator_;
public:
  using value_type = typename Generator::value_type;

  void Seed(unsigned value) {
    generator_.seed(value);
  }

  value_type GetRandomValue() {
    return generator_.get();
  }
};

template<typename Set, typename UseHugePages, 
  typename RandomGenerator=my_rand::SimpleIntGenerator>
class SetFixture : public benchmark::Fixture, 
  public FixtureWithRandom<RandomGenerator> {
public:
  using value_type = typename Set::value_type;
  using actual_allocator_type = typename Set::allocator_type;
  static_assert(
    std::is_same_v<mmap_test::AllocAdapter<value_type>, actual_allocator_type>);

  void SetUp(::benchmark::State& state) {
    BaseFixture::SetUp(state);
  }

  Set CreateSet() {
    mmap_test::AllocAdapter<value_type> tmp_allocator;
    if constexpr (UseHugePages::value) {
      tmp_allocator = mmap_test::AllocAdapter<value_type>{globl_pool_huge};
    } else {
      tmp_allocator = mmap_test::AllocAdapter<value_type>{globl_pool_reg};
    }
    return Set{std::less<int>{}, tmp_allocator};
  }

  void TearDown(::benchmark::State& state) {
    (void)state;
    BaseFixture::TearDown();
  }
};

template<typename UnorderedSet, typename UseHugePages,
  typename RandomGenerator=my_rand::SimpleIntGenerator>
class UnorderedSetFixture : public benchmark::Fixture, 
  public FixtureWithRandom<RandomGenerator> {
public:
  using value_type = typename UnorderedSet::value_type;
  using actual_allocator_type = typename UnorderedSet::allocator_type;
  static_assert(
    std::is_same_v<mmap_test::AllocAdapter<value_type>, actual_allocator_type>);

  void SetUp(::benchmark::State& state) {
    BaseFixture::SetUp(state);
  }

  UnorderedSet CreateUnorderedSet() {
    mmap_test::AllocAdapter<value_type> tmp_allocator;
    if constexpr (UseHugePages::value) {
      tmp_allocator = mmap_test::AllocAdapter<value_type>{globl_pool_huge};
    } else {
      tmp_allocator = mmap_test::AllocAdapter<value_type>{globl_pool_reg};
    }
    return UnorderedSet{tmp_allocator};
  }

  void TearDown(::benchmark::State& state) {
    (void)state;
    BaseFixture::TearDown();
  }
};

template<typename Vector, typename UseHugePages, 
  typename RandomGenerator=my_rand::SimpleIntGenerator>
class VectorFixture : public benchmark::Fixture, 
  public FixtureWithRandom<RandomGenerator> {
public:
  using value_type = typename Vector::value_type;
  using actual_allocator_type = typename Vector::allocator_type;
  static_assert(
    std::is_same_v<mmap_test::AllocAdapter<value_type>, actual_allocator_type>);

  void SetUp(::benchmark::State& state) {
    BaseFixture::SetUp(state);
  }

  Vector CreateVector() {
    mmap_test::AllocAdapter<value_type> tmp_allocator;
    if constexpr (UseHugePages::value) {
      tmp_allocator = mmap_test::AllocAdapter<value_type>{globl_pool_huge};
    } else {
      tmp_allocator = mmap_test::AllocAdapter<value_type>{globl_pool_reg};
    }
    return Vector{tmp_allocator};
  }

  void TearDown(::benchmark::State& state) {
    (void)state;
    BaseFixture::TearDown();
  }
};

BENCHMARK_TEMPLATE_METHOD_F(SetFixture, SetInsertBench)(benchmark::State& st) {
  for(auto _: st) {
    st.PauseTiming();
    auto test_set = this->CreateSet();
    this->Seed(0);
    st.ResumeTiming();
    for(std::size_t i = 0; i < (std::size_t)st.range(0); ++i) {
      test_set.insert(this->GetRandomValue());
      benchmark::DoNotOptimize(test_set);
      benchmark::ClobberMemory();
    }
  }
}

BENCHMARK_TEMPLATE_METHOD_F(SetFixture, SetEqualRangeBench)(benchmark::State& st) {
  for(auto _: st) {
    st.PauseTiming();
    auto test_set = this->CreateSet();
    this->Seed(0);
    for(std::size_t i = 0; i < (std::size_t)st.range(0); ++i) {
      test_set.insert(this->GetRandomValue());
    }
    st.ResumeTiming();
    for(std::size_t i = 0; i < (std::size_t)st.range(0); ++i) {
      auto er = test_set.equal_range(this->GetRandomValue());
      benchmark::DoNotOptimize(er);
      benchmark::ClobberMemory();
    }
  }
}

BENCHMARK_TEMPLATE_METHOD_F(UnorderedSetFixture, UnorderedSetInsertBench)(benchmark::State& st) {
  for(auto _: st) {
    st.PauseTiming();
    auto test_set = this->CreateUnorderedSet();
    this->Seed(0);
    test_set.reserve(st.range(0) / 128);
    benchmark::ClobberMemory();
    st.ResumeTiming();
    for(std::size_t i = 0; i < (std::size_t)st.range(0); ++i) {
      auto res = test_set.insert(this->GetRandomValue());
      benchmark::DoNotOptimize(res);
      benchmark::DoNotOptimize(test_set);
      benchmark::ClobberMemory();
    }
  }
}

BENCHMARK_TEMPLATE_METHOD_F(VectorFixture, BucketTraversal)(benchmark::State& st) {
  for(auto _: st) {
    st.PauseTiming();
    auto test_vec = this->CreateVector();
    this->Seed(0);
    test_vec.resize(st.range(0), 15);
    st.ResumeTiming();
    const std::size_t kBucketSize = st.range(1);
    for(std::size_t i = 0; i < kBucketSize; ++i) {
      for(std::size_t j = i; j < (std::size_t)st.range(0); j += kBucketSize) {
        test_vec[j] = this->GetRandomValue();
        benchmark::DoNotOptimize(test_vec[j]);
        benchmark::ClobberMemory();
      }
    }
  }
}

//BENCHMARK_TEMPLATE_INSTANTIATE_F(UnorderedSetFixture, UnorderedSetInsertBench, std::unordered_set<int, std::hash<int>, std::equal_to<int>, mmap_test::AllocAdapter<int>>, std::false_type)->RangeMultiplier(4)->Range(1LL << 13, 1LL << 19);
//BENCHMARK_TEMPLATE_INSTANTIATE_F(UnorderedSetFixture, UnorderedSetInsertBench, std::unordered_set<int, std::hash<int>, std::equal_to<int>, mmap_test::AllocAdapter<int>>, std::true_type)->RangeMultiplier(4)->Range(1LL << 13, 1LL << 19);
BENCHMARK_TEMPLATE_INSTANTIATE_F(SetFixture, SetInsertBench, std::set<int, std::less<int>, mmap_test::AllocAdapter<int>>, std::false_type)->RangeMultiplier(4)->Range(1LL << 13, 1LL << 23);
BENCHMARK_TEMPLATE_INSTANTIATE_F(SetFixture, SetInsertBench, std::set<int, std::less<int>, mmap_test::AllocAdapter<int>>, std::true_type)->RangeMultiplier(4)->Range(1LL << 13, 1LL << 23);
BENCHMARK_TEMPLATE_INSTANTIATE_F(SetFixture, SetInsertBench, my_stl::Set<int, std::less<int>, mmap_test::AllocAdapter<int>, trees::avl_tag_t>, std::false_type)->RangeMultiplier(4)->Range(1LL << 13, 1LL << 23);
BENCHMARK_TEMPLATE_INSTANTIATE_F(SetFixture, SetInsertBench, my_stl::Set<int, std::less<int>, mmap_test::AllocAdapter<int>, trees::avl_tag_t>, std::true_type)->RangeMultiplier(4)->Range(1LL << 13, 1LL << 23);
BENCHMARK_TEMPLATE_INSTANTIATE_F(SetFixture, SetEqualRangeBench, std::set<int, std::less<int>, mmap_test::AllocAdapter<int>>, std::false_type)->RangeMultiplier(4)->Range(1LL << 13, 1LL << 23);
BENCHMARK_TEMPLATE_INSTANTIATE_F(SetFixture, SetEqualRangeBench, std::set<int, std::less<int>, mmap_test::AllocAdapter<int>>, std::true_type)->RangeMultiplier(4)->Range(1LL << 13, 1LL << 23);
BENCHMARK_TEMPLATE_INSTANTIATE_F(SetFixture, SetEqualRangeBench, my_stl::Set<int, std::less<int>, mmap_test::AllocAdapter<int>, trees::avl_tag_t>, std::false_type)->RangeMultiplier(4)->Range(1LL << 13, 1LL << 23);
BENCHMARK_TEMPLATE_INSTANTIATE_F(SetFixture, SetEqualRangeBench, my_stl::Set<int, std::less<int>, mmap_test::AllocAdapter<int>, trees::avl_tag_t>, std::true_type)->RangeMultiplier(4)->Range(1LL << 13, 1LL << 23);
BENCHMARK_TEMPLATE_INSTANTIATE_F(VectorFixture, BucketTraversal, std::vector<int, mmap_test::AllocAdapter<int>>, std::false_type)->ArgsProduct({benchmark::CreateRange(1LL << 15, 1LL << 23, 4), benchmark::CreateRange(1LL << 13, 1LL << 13, 2)});
BENCHMARK_TEMPLATE_INSTANTIATE_F(VectorFixture, BucketTraversal, std::vector<int, mmap_test::AllocAdapter<int>>, std::true_type)->ArgsProduct({benchmark::CreateRange(1LL << 15, 1LL << 23, 4), benchmark::CreateRange(1LL << 13, 1LL << 13, 2)});
BENCHMARK_MAIN();
