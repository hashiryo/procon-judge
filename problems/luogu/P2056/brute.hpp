#pragma once
// 愚直解 (pj testdata crosscheck 用)。問いのたびに、明かりの消えている頂点それぞれから幅優先で距離を出し、
// 明かりの消えている頂点どうしの最大を取る。小さい入力だけを想定する。
#include <algorithm>
#include <array>
#include <cstddef>
#include <utility>
#include <vector>
#include "pj.hpp"

struct Solver {
  int n;
  std::vector<std::vector<int>> g;
  std::vector<char> act;  // 明かりが消えている (有効な) 頂点
  Solver(int n_, const std::vector<std::array<int, 2>>& es) : n(n_), g(std::size_t(n_)), act(std::size_t(n_), 1) {
    for (const auto& e : es) g[e[0]].push_back(e[1]), g[e[1]].push_back(e[0]);
  }
  long long query() const {
    long long best = -1;
    int seen = 0;
    std::vector<int> dist(std::size_t(n), -1), q;
    for (int s = 0; s < n; ++s) {
      if (!act[s]) continue;
      ++seen;
      std::fill(dist.begin(), dist.end(), -1);
      q.clear(), q.push_back(s), dist[s] = 0;
      for (std::size_t i = 0; i < q.size(); ++i) {
        const int v = q[i];
        for (const int u : g[v])
          if (dist[u] < 0) dist[u] = dist[v] + 1, q.push_back(u);
      }
      for (int v = 0; v < n; ++v)
        if (act[v]) best = std::max(best, (long long)dist[v]);
    }
    if (seen == 0) return -1;
    if (seen == 1) return 0;
    return best;
  }
  std::vector<long long> run(const std::vector<std::array<int, 2>>& ops) {
    std::vector<long long> ans;
    ans.reserve(ops.size());
    for (const auto& e : ops) {
      if (e[0] == 0) act[e[1]] ^= 1;
      else ans.push_back(query());
    }
    return ans;
  }
};
