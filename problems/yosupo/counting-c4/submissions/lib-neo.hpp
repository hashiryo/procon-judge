#pragma once
// NeoLibrary の four_cycles_per_edge (neo/algo/count/graph/four_cycles.hpp)。この問題で書き比べた simple_bitset の提出と
// 同じ中身 (CSR の 2 回の走査と、単純なグラフで頂点が少ないときの bitset の道) で、前処理 (同じ両端の辺の圧縮、次数の
// 順位、CSR、整列) を関数の中で行うため、計測区間の中に入る。
#include <array>
#include <cstddef>
#include <vector>
#include "neo/algo/count/graph/four_cycles.hpp"
struct Solver {
  int n;
  std::vector<std::array<int, 2>> es;
  std::vector<long long> ans;

  Solver(int n_, std::vector<int> a, std::vector<int> b) : n(n_), es(a.size()) {
    for (std::size_t i = 0; i < a.size(); ++i) es[i] = {a[i], b[i]};
  }

  void run() { ans = four_cycles_per_edge(n, es); }

  const std::vector<long long>& answers() const { return ans; }
};
