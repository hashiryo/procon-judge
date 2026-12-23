#pragma once
// N = a^2 + b^2 の組を全部出す。
//
// NeoLibrary の two_squares_all (0 <= a <= b の組を全部) を使い、(a, b) と (b, a) の両方を出す。
#include <utility>
#include <vector>
#include "neo/algo/compute/nt/two_squares.hpp"

struct Solver {
  u64 n;
  std::vector<std::pair<u64, u64>> res;

  explicit Solver(u64 n_) : n(n_) {}

  void run() {
    const auto v = two_squares_all(n);
    res.clear();
    res.reserve(v.size() * 2);
    for (auto &[a, b] : v) {
      res.emplace_back(a, b);
      if (a != b) res.emplace_back(b, a);
    }
  }

  const std::vector<std::pair<u64, u64>> &answer() const { return res; }
};
