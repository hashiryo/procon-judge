#pragma once
// k 番目までの s-t 歩行を、NeoLibrary の k_shortest_walks で解く。足りない分は -1 で埋める。
#include <array>
#include <utility>
#include <vector>
#include "neo/algo/compute/graph/k_shortest_walk.hpp"

struct Solver {
  int n, s, t, k;
  std::vector<std::array<int, 2>> es;
  std::vector<long long> w;
  std::vector<long long> ans;

  Solver(int n_, int s_, int t_, int k_, std::vector<int> a, std::vector<int> b, std::vector<long long> c)
      : n(n_), s(s_), t(t_), k(k_), w(std::move(c)) {
    es.resize(a.size());
    for (size_t i = 0; i < a.size(); ++i) es[i] = {a[i], b[i]};
  }
  void run() {
    ans = k_shortest_walks(n, s, t, k, es, w);
    ans.resize(k, -1);
  }
  const std::vector<long long> &answer() const { return ans; }
};
