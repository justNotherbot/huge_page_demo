#pragma once

#include <concepts>
#include <random>

namespace my_rand {

namespace requirements {

template<typename T>
concept RandomGenerator = 
  std::default_initializable<T> && requires(T a, unsigned v) {
  typename T::value_type;

  { a.seed(v) };

  { a.get() } -> std::convertible_to<typename T::value_type>;
};
} // namespace requirements

class SimpleIntGenerator {
public:
  using value_type = int;

  void seed(unsigned num) {
    std::srand(num);
  }

  int get() {
    return std::rand();
  }
};

class UniformMersenneIntGenerator {
public:
  using value_type = int;
private:
  std::mt19937 generator_;
  std::uniform_int_distribution<value_type> unidist_;
public:
  void seed(unsigned num) {
    generator_ = std::mt19937(num);
  }

  int get() {
    return unidist_(generator_);
  }
};
} // namespace my_rand
