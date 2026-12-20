#pragma once
// pj testdata crosscheck の愚直解。すべての単純道を DFS で試し、k 頂点の道があればその頂点の列を
// 返す。小さい入力 (seed 1000 以上、n <= 12) だけを想定する。
#include <algorithm>
#include <array>
#include <cassert>
#include <vector>

inline std::vector<int> solve(int n, const std::vector<std::array<int, 2>> &es, int k) {
  assert(n <= 12);
  if (k <= 0 || k > n) return {};
  if (k == 1) return {0};
  std::vector<std::vector<int>> adj(n);
  for (const auto &e : es) {
    const int u = e[0], v = e[1];
    assert(0 <= u && u < n && 0 <= v && v < n);
    if (u == v) continue;
    adj[u].push_back(v);
    adj[v].push_back(u);
  }
  std::vector<char> used(n, 0);
  std::vector<int> path;
  auto dfs = [&](auto &&self, int u) -> bool {
    if ((int)path.size() == k) return true;
    for (int v : adj[u]) {
      if (used[v]) continue;
      used[v] = 1;
      path.push_back(v);
      if (self(self, v)) return true;
      path.pop_back();
      used[v] = 0;
    }
    return false;
  };
  for (int s = 0; s < n; ++s) {
    std::fill(used.begin(), used.end(), 0);
    path.clear();
    used[s] = 1;
    path.push_back(s);
    if (dfs(dfs, s)) return path;
  }
  return {};
}
