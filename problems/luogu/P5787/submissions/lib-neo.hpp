#pragma once
// NeoLibrary の OfflineDynamicBipartiteness で解く。時刻 t ごとに、l = t の辺を link し、r = t の辺を
// cut してから query する。link が返す辺の番号を覚えておき、cut に渡す。l = r の辺は、同じ時刻に
// link してすぐ cut するので、どの問いの時刻にも生きない。
#include <array>
#include <cstddef>
#include <vector>
#include "pj.hpp"
#include "neo/base/ds/graph/OfflineDynamicBipartiteness.hpp"

struct Solver {
  int n, k;
  explicit Solver(int n_, int k_) : n(n_), k(k_) {}

  std::vector<char> run(const std::vector<std::array<long long, 4>>& es) {
    const int m = int(es.size());
    std::vector<std::vector<int>> by_l(std::size_t(k) + 1), by_r(std::size_t(k) + 1);
    for (int i = 0; i < m; ++i) by_l[es[i][2]].push_back(i), by_r[es[i][3]].push_back(i);
    OfflineDynamicBipartiteness f(n);
    std::vector<int> id(std::size_t(m), -1);
    for (int t = 0; t < k; ++t) {
      for (const int e : by_l[t]) id[e] = f.link(int(es[e][0]), int(es[e][1]));
      for (const int e : by_r[t])
        if (id[e] >= 0) f.cut(id[e]);
      f.query();
    }
    return f.solve();
  }
};
