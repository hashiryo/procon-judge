#pragma once
// NeoLibrary の count_four_cycles_per_edge (neo/algo/count/graph/count_four_cycles.hpp、sirkit の写し) を使う。同じ問題の写し yosupo_422037.hpp と、
// ライブラリ部分を NeoLibrary から読むほかは同じ中身。
#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>
#include "neo/algo/count/graph/count_four_cycles.hpp"
struct Solver {
  int n;
  std::vector<std::pair<int, int>> edges;
  std::vector<long long> ans;
  Solver(int n_, std::vector<int> a, std::vector<int> b) : n(n_), edges(a.size()) {
    for (std::size_t i = 0; i < a.size(); ++i) edges[i] = {a[i], b[i]};
  }
  void run() {
    const auto c = count_four_cycles_per_edge(n, edges);
    ans.assign(c.begin(), c.end());
  }
  const std::vector<long long> &answers() const { return ans; }
};
