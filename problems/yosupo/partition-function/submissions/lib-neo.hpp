#pragma once
#include "common.hpp"
#include "neo/algo/count/nt/partition_function.hpp"
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/ntt.hpp"

// 五角数定理で Π(1 - x^j) の逆元を取る O(N log N)。
struct Solver {
  using K= ZMod<998244353>;

  int n;
  std::vector<K> p;

  explicit Solver(int n): n(n) {}

  void run() { p= partition_function<K>(n); }

  std::vector<i64> answer() const {
    std::vector<i64> r(p.size());
    for (std::size_t i= 0; i < p.size(); ++i) r[i]= p[i].val();
    return r;
  }
};
