#include <cstddef>
#include <functional>
#include <iostream>
#include <set>
#include <type_traits>
#include <unordered_set>
#include <vector>

#include <benchmark/benchmark.h>

#include <containers.hpp>

#include "fixtures.hpp"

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
    st.PauseTiming();
    this->FreeMemory();
    st.ResumeTiming();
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
    st.PauseTiming();
    this->FreeMemory();
    st.ResumeTiming();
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
    st.PauseTiming();
    this->FreeMemory();
    st.ResumeTiming();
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
    st.PauseTiming();
    this->FreeMemory();
    st.ResumeTiming();
  }
}

BENCHMARK_TEMPLATE_INSTANTIATE_F(UnorderedSetFixture, UnorderedSetInsertBench, std::unordered_set<int, std::hash<int>, std::equal_to<int>, mmap_test::AllocAdapter<int>>, std::false_type)->RangeMultiplier(4)->Range(1LL << 13, 1LL << 19);
BENCHMARK_TEMPLATE_INSTANTIATE_F(UnorderedSetFixture, UnorderedSetInsertBench, std::unordered_set<int, std::hash<int>, std::equal_to<int>, mmap_test::AllocAdapter<int>>, std::true_type)->RangeMultiplier(4)->Range(1LL << 13, 1LL << 19);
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
