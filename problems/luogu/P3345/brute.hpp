#pragma once
// 愚直解 (pj testdata crosscheck 用)。各操作のあとに、供給所の候補をすべて試す。候補 u ごとに木を深さ優先で
// たどって距離を出し、Σ d_v dist(u, v) を取って最小を答える。小さい入力だけを想定する。
#include <algorithm>
#include <array>
#include <climits>
#include <cstddef>
#include <utility>
#include <vector>
#include "pj.hpp"

struct Solver {
  int n;
  std::vector<std::vector<std::pair<int, int>>> g;  // (隣, 重み)
  std::vector<long long> d;
  Solver(int n_, const std::vector<std::array<int, 3>>& es) : n(n_), g(std::size_t(n_)), d(std::size_t(n_), 0) {
    for (const auto& e : es) g[e[0]].push_back({e[1], e[2]}), g[e[1]].push_back({e[0], e[2]});
  }
  long long best_cost() {
    std::vector<long long> dist(std::size_t(n), 0);
    std::vector<char> seen(std::size_t(n), 0);
    std::vector<int> st;
    long long best = LLONG_MAX;
    for (int u = 0; u < n; ++u) {
      std::fill(seen.begin(), seen.end(), 0);
      st.clear(), st.push_back(u), seen[u] = 1, dist[u] = 0;
      while (!st.empty()) {
        const int v = st.back();
        st.pop_back();
        for (const auto& [to, w] : g[v])
          if (!seen[to]) seen[to] = 1, dist[to] = dist[v] + w, st.push_back(to);
      }
      long long cost = 0;
      for (int v = 0; v < n; ++v) cost += d[v] * dist[v];
      if (cost < best) best = cost;
    }
    return best;
  }
  std::vector<long long> run(const std::vector<std::array<long long, 2>>& ops) {
    std::vector<long long> ans;
    ans.reserve(ops.size());
    for (const auto& e : ops) {
      d[std::size_t(e[0])] += e[1];
      ans.push_back(best_cost());
    }
    return ans;
  }
};
