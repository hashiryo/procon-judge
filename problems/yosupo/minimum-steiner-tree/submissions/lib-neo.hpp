#pragma once
// 最小 Steiner 木を、NeoLibrary の minimum_steiner_tree で解く。
#include <array>
#include <utility>
#include <vector>
#include "neo/algo/optimize/spanning/minimum_steiner_tree.hpp"

struct Solver {
  int n;
  std::vector<std::array<int, 2>> es;
  std::vector<long long> w;
  std::vector<int> terminals;
  long long sum = 0;
  std::vector<int> chosen;

  Solver(int n_, const std::vector<int> &u, const std::vector<int> &v, const std::vector<long long> &w_,
         const std::vector<int> &terminals_)
      : n(n_), w(w_), terminals(terminals_) {
    es.resize(u.size());
    for (size_t i = 0; i < u.size(); ++i) es[i] = {u[i], v[i]};
  }
  void run() {
    auto res = minimum_steiner_tree(n, es, w, terminals);
    sum = res.first, chosen = std::move(res.second);
  }
  long long weight() const { return sum; }
  const std::vector<int> &edges() const { return chosen; }
};
