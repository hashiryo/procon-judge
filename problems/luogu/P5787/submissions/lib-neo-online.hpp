#pragma once
// NeoLibrary の RandomizedOnlineDynamicBipartiteness で解く。オフライン版の lib-neo と同じく時刻 t ごとに
// l = t の辺を link し、r = t の辺を cut してから、その時刻の答えをその場で bipartite() で受ける。
// オフライン版と違い、寿命のセグ木に積まずに 1 つの時刻ずつ進める。l = r の辺は、同じ時刻に link して
// すぐ cut するので、どの問いの時刻にも生きない。
#include <array>
#include <cstddef>
#include <vector>
#include "pj.hpp"
#include "neo/base/ds/graph/RandomizedOnlineDynamicBipartiteness.hpp"

struct Solver {
  int n, k;
  explicit Solver(int n_, int k_) : n(n_), k(k_) {}

  std::vector<char> run(const std::vector<std::array<long long, 4>>& es) {
    const int m = int(es.size());
    std::vector<std::vector<int>> by_l(std::size_t(k) + 1), by_r(std::size_t(k) + 1);
    for (int i = 0; i < m; ++i) by_l[es[i][2]].push_back(i), by_r[es[i][3]].push_back(i);
    RandomizedOnlineDynamicBipartiteness f(n);
    std::vector<int> id(std::size_t(m), -1);
    std::vector<char> ans;
    ans.reserve(std::size_t(k));
    for (int t = 0; t < k; ++t) {
      for (const int e : by_l[t]) id[e] = f.link(int(es[e][0]), int(es[e][1]));
      for (const int e : by_r[t])
        if (id[e] >= 0) f.cut(id[e]);
      ans.push_back(f.bipartite() ? 1 : 0);
    }
    return ans;
  }
};
