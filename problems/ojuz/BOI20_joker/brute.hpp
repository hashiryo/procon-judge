#pragma once
// 愚直解 (pj testdata crosscheck 用)。問いのたびに、除く区間の外の辺で隣接を作り、幅優先探索で 2 色に塗って、
// 奇閉路があるかを見る。n, m, q が小さい入力だけを想定する。
#include <algorithm>
#include <cstddef>
#include <utility>
#include <vector>
#include "pj.hpp"

struct Solver {
  int n;
  explicit Solver(int n_) : n(n_) {}
  std::vector<char> run(const std::vector<std::pair<int, int>>& edges, const std::vector<std::pair<int, int>>& queries) {
    const int m = (int)edges.size();
    std::vector<std::vector<int>> g(static_cast<std::size_t>(n));
    std::vector<int> col(static_cast<std::size_t>(n)), que;
    que.reserve(std::size_t(n));
    std::vector<char> ans;
    ans.reserve(queries.size());
    for (const auto& q : queries) {
      for (auto& row : g) row.clear();
      for (int i = 0; i < m; ++i) {
        if (q.first <= i && i <= q.second) continue;
        const int u = edges[i].first, v = edges[i].second;
        g[u].push_back(v), g[v].push_back(u);
      }
      std::fill(col.begin(), col.end(), -1);
      bool ok = true;
      for (int s = 0; s < n && ok; ++s) {
        if (col[s] >= 0) continue;
        col[s] = 0, que.clear(), que.push_back(s);
        for (std::size_t h = 0; h < que.size() && ok; ++h) {
          const int x = que[h];
          for (const int y : g[x]) {
            if (col[y] < 0) col[y] = col[x] ^ 1, que.push_back(y);
            else if (col[y] == col[x]) {
              ok = false;
              break;
            }
          }
        }
      }
      ans.push_back(ok ? 0 : 1);  // 二部でなければ奇閉路がある
    }
    return ans;
  }
};
