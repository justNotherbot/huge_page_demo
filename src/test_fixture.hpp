#pragma once

#include <cassert>

#include <algorithm>
#include <chrono>
#include <concepts>
#include <optional>
#include <random>
#include <thread>

#include "stl_adapter.hpp"

namespace mmap_test {

namespace requirements {

template<typename T>
concept TestableObject = requires(T a) {
  { a.GetCntWantedPages() } -> std::convertible_to<std::size_t>;
};

template<typename T>
concept TestContext = requires(T a)  {
  { a.StartTime() } -> std::convertible_to<void>;
  { a.EndTime() } -> std::convertible_to<void>;
  { a.Finish() };
  { a.GetRandomValue() };
  { a.allocator };
};

template<typename T>
concept TimeDevice = std::semiregular<T> && requires(T a) {
  { a.Start() } -> std::convertible_to<void>;
  { a.End() } -> std::convertible_to<double>;
};

template<typename T>
concept MeasurementStorage = requires(T a, double b) {
  { a.Add(b) };
};

template<typename T>
concept TestFixture = requires(T a, bool x) {
  { a.Init(x) } -> std::convertible_to<void>;
  { a.Run() } -> std::convertible_to<void>;
  { a.Destroy() } -> std::convertible_to<void>;
};
} // namespace requirements

class DefaultTimeDevice {
  using clock_type = std::chrono::high_resolution_clock;
  using time_point = decltype(clock_type::now());
  std::optional<time_point> last_ = std::nullopt;
public:
  void Start() noexcept {
    last_ = clock_type::now();
  }

  double End() noexcept {
    assert(last_ != std::nullopt);
    time_point current = clock_type::now();
    double seconds = std::chrono::duration_cast<std::chrono::milliseconds>(
      current - *last_).count() / 1000.0;
    return seconds;
  }
};

class DefaultIntRandomGenerator {
public:
  int GetRandomValue() {
    return std::rand();
  }
};

class EmptyTestStorage {
public:
  void Add(double x) {}
};

template<requirements::TestableObject TestObject, 
  requirements::MeasurementStorage MStorage,
  std::size_t CntMeasurements,
  requirements::TimeDevice TDevice = DefaultTimeDevice, 
  typename RandomGenerator = DefaultIntRandomGenerator>
class TestFixture {
  MStorage storage_;
  TestObject test_obj_;
  mmap_test::HugePagePool pool_;

  using value_type = typename TestObject::Value;

  class Context {
    std::size_t cnt_saved_ = 0;
    RandomGenerator rand_;
    TDevice time_device_;
    MStorage storage_;
  public:
    AllocAdapter<value_type> allocator;

    Context(MStorage storage, AllocAdapter<value_type> alloc) : storage_{storage}, allocator{alloc} {}

    std::size_t GetCntSaved() { return cnt_saved_; }

    value_type GetRandomValue() { return rand_.GetRandomValue(); }

    void StartTime() { time_device_.Start(); }

    void EndTime() { 
      assert(cnt_saved_ < CntMeasurements);
      storage_.Add(time_device_.End()); ++cnt_saved_;
    }

    void Finish() {
      assert(cnt_saved_ == CntMeasurements);
    }
  };
public:
  template<
    requirements::TestableObject OtherTestObject, 
    requirements::MeasurementStorage OtherMStorage,
    std::size_t OtherCntMeasurements,
    requirements::TimeDevice OtherTDevice = DefaultTimeDevice, 
    typename OtherRandomGenerator = DefaultIntRandomGenerator
  >
  struct Rebind {
    using other = TestFixture<
      OtherTestObject,
      OtherMStorage,
      OtherCntMeasurements,
      OtherTDevice,
      OtherRandomGenerator>;
  };

  TestFixture(MStorage storage) : storage_{storage} {}

  void Init(bool use_huge) {
    if(use_huge) {
      printf("Initializing: will use huge pages\n");
    } else {
      printf("Initializing: will use regular pages\n");
    }
    pool_.Init(use_huge, test_obj_.GetCntWantedPages());
    auto err = pool_.GetInitError();
    switch (err)
    {
    case mmap_test::HugePagePool::InitError::kMmapFail:
      std::fprintf(stderr, "Failed to mmap\n");
      std::exit(0);
    case mmap_test::HugePagePool::InitError::kUnableHugePage:
      std::fprintf(stderr, "Huge pages not supported\n");
      std::exit(0);
    default:
      break;
    }
    pool_.Warmup();
  }

  void Run() {
    Context test_context{storage_, AllocAdapter<value_type>{pool_}};
    test_obj_.Run(test_context);
  }

  void Destroy() {
    pool_.Destroy();
    printf("End of test\n");
  }
};

template<requirements::TestableObject TestObject, 
  std::size_t CntMeasurements,
  std::size_t CntRuns,
  requirements::TimeDevice TDevice = DefaultTimeDevice, 
  typename RandomGenerator = DefaultIntRandomGenerator,
  requirements::TestFixture Fixture=TestFixture<TestObject, EmptyTestStorage, CntMeasurements>>
class BenchmarkRunner {
  struct stats_t {
    double avg_val;
    double min_val;
    double max_val;

    stats_t(const double* sequence, std::size_t cnt) {
      assert(cnt);
      avg_val = sequence[0];
      min_val = sequence[0];
      max_val = sequence[0];
      for(std::size_t i = 1; i < cnt; ++i) {
        avg_val += sequence[i];
        min_val = std::min(min_val, sequence[i]);
        max_val = std::max(max_val, sequence[i]);
      }
      avg_val /= (double)cnt;
    }

    void Display() {
      std::printf("min: %f avg: %f max: %f", min_val, avg_val, max_val);
    }
  };

  class DataManager {
    double data_[CntMeasurements][CntRuns];
    std::size_t run_ = 0U;
    std::size_t measurement_ = 0U;

  public:
    void Add(double x) {
      assert(run_ < CntRuns && measurement_ < CntMeasurements);
      data_[measurement_][run_] = x;
      ++measurement_;
      if(measurement_ == CntMeasurements) {
        ++run_;
        measurement_ = 0;
      }
    }

    void DisplayData(const char* names[CntMeasurements]) const {
      for(std::size_t i = 0; i < CntMeasurements; ++i) {
        stats_t stats{data_[i], CntRuns};
        std::printf("%s: ", names[i]);
        stats.Display();
        std::printf("\n");
      }
    }
  };

  class DataManagerHandle {
    DataManager* data_;
  public:
    DataManagerHandle(DataManager* manager) : data_{manager} {}

    void Add(double x) {
      data_->Add(x);
    }
  };

  DataManager manager_hugepage_;
  DataManager manager_regular_;
  const char* bench_name_;
  const char* (*names_)[CntMeasurements];

  using fixture_type = typename Fixture::Rebind<TestObject, DataManagerHandle, CntMeasurements, TDevice, RandomGenerator>::other;

  void RunBenchmark(DataManager* manager, unsigned char delay_sec, bool use_huge) {
    for(std::size_t i = 0; i < CntRuns; ++i) {
      fixture_type fixture{DataManagerHandle{manager}};
      fixture.Init(use_huge);
      fixture.Run();
      fixture.Destroy();
      if(i + 1 < CntRuns) {
        std::this_thread::sleep_for(std::chrono::seconds(delay_sec));
      }
    }
  }
public:
  BenchmarkRunner(const char* name, const char* (*names)[CntMeasurements], 
    unsigned char delay_sec, unsigned char mask) : 
    bench_name_{name}, names_{names} {
    if(mask & 1) {
      RunBenchmark(&manager_hugepage_, delay_sec, false);
    }
    if(mask & 2) {
      RunBenchmark(&manager_regular_, delay_sec, true);
    }
  }

  ~BenchmarkRunner() {
    std::printf("%s\n", bench_name_);
    std::printf("Result with huge pages\n");
    manager_hugepage_.DisplayData(*names_);
    std::printf("Result without huge pages\n");
    manager_regular_.DisplayData(*names_);
  }
};
} // namespace mmap_test

