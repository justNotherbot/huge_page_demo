#pragma once

#include <type_traits>

#include <benchmark/benchmark.h>

#include <paged_arena.hpp>
#include <stl_adapter.hpp>

#include "bench_base.hpp"
#include "random_gen.hpp"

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

template<typename UseHugePages>
class FixtureWithPool {
  mmap_test::PagedArena* arena_ptr_;
public:
  FixtureWithPool() {
    arena_ptr_ = my_bench_base::GetArena((bool)UseHugePages::value);
  }

  mmap_test::PagedArena* GetArena() {
    return arena_ptr_;
  }

  void FreeMemory() {
    arena_ptr_->Reset();
  }
};

template<typename Set, typename UseHugePages, 
  typename RandomGenerator=my_rand::SimpleIntGenerator>
class SetFixture : public benchmark::Fixture, 
  public FixtureWithRandom<RandomGenerator>,
  public FixtureWithPool<UseHugePages> {
public:
  using value_type = typename Set::value_type;
  using actual_allocator_type = typename Set::allocator_type;
  static_assert(
    std::is_same_v<mmap_test::AllocAdapter<value_type>, actual_allocator_type>);

  void SetUp(::benchmark::State& state) {
    my_bench_base::BaseFixture::SetUp(state);
  }

  Set CreateSet() {
    mmap_test::AllocAdapter<value_type> tmp_allocator = 
      mmap_test::AllocAdapter<value_type>{*(this->GetArena())};
    return Set{std::less<int>{}, tmp_allocator};
  }

  void TearDown(::benchmark::State& state) {
    (void)state;
    this->FreeMemory();
  }
};

template<typename UnorderedSet, typename UseHugePages,
  typename RandomGenerator=my_rand::SimpleIntGenerator>
class UnorderedSetFixture : public benchmark::Fixture, 
  public FixtureWithRandom<RandomGenerator>,
  public FixtureWithPool<UseHugePages> {
public:
  using value_type = typename UnorderedSet::value_type;
  using actual_allocator_type = typename UnorderedSet::allocator_type;
  static_assert(
    std::is_same_v<mmap_test::AllocAdapter<value_type>, actual_allocator_type>);

  void SetUp(::benchmark::State& state) {
    my_bench_base::BaseFixture::SetUp(state);
  }

  UnorderedSet CreateUnorderedSet() {
    mmap_test::AllocAdapter<value_type> tmp_allocator = 
      mmap_test::AllocAdapter<value_type>{*(this->GetArena())};
    return UnorderedSet{tmp_allocator};
  }

  void TearDown(::benchmark::State& state) {
    (void)state;
    this->FreeMemory();
  }
};

template<typename Vector, typename UseHugePages, 
  typename RandomGenerator=my_rand::SimpleIntGenerator>
class VectorFixture : public benchmark::Fixture, 
  public FixtureWithRandom<RandomGenerator>,
  public FixtureWithPool<UseHugePages> {
public:
  using value_type = typename Vector::value_type;
  using actual_allocator_type = typename Vector::allocator_type;
  static_assert(
    std::is_same_v<mmap_test::AllocAdapter<value_type>, actual_allocator_type>);

  void SetUp(::benchmark::State& state) {
    my_bench_base::BaseFixture::SetUp(state);
  }

  Vector CreateVector() {
    mmap_test::AllocAdapter<value_type> tmp_allocator = 
      mmap_test::AllocAdapter<value_type>{*(this->GetArena())};
    return Vector{tmp_allocator};
  }

  void TearDown(::benchmark::State& state) {
    (void)state;
    this->FreeMemory();
  }
};