#pragma once
// NeoLibrary の four_cycles_per_edge (neo/algo/count/graph/four_cycles.hpp)。順位の低い頂点だけを通る 2 歩の道の走査と、共通の
// 隣の数の表を、手間の見積もりで選ぶ。前処理 (次数の順位、同じ両端の辺の圧縮、隣接) も関数の中で行うため、計測区間の中に入る。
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
