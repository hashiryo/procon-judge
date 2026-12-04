#pragma once
// 最小直径全域木を、NeoLibrary の minimum_diameter_spanning_tree で解く。
#include <array>
#include <utility>
#include <vector>
#include "neo/algo/optimize/spanning/minimum_diameter_spanning_tree.hpp"

struct Solver {
  int n;
  std::vector<std::array<int, 2>> es;
  std::vector<long long> w;
  long long diam = 0;
  std::vector<int> chosen;

  Solver(int n_, std::vector<int> a, std::vector<int> b, std::vector<long long> c) : n(n_), w(std::move(c)) {
    es.resize(a.size());
    for (size_t i = 0; i < a.size(); ++i) es[i] = {a[i], b[i]};
  }
  void run() {
    auto res = minimum_diameter_spanning_tree(n, es, w);
    diam = res.first, chosen = std::move(res.second);
  }
  long long diameter() const { return diam; }
  const std::vector<int> &edges() const { return chosen; }
};
