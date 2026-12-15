#pragma once
// 愚直解 (pj testdata crosscheck 用)。時刻ごとに、生きている辺で幅優先探索をして 2 色に塗り、
// グラフ全体が二部かを出す。自己ループがあればその時刻は二部でない。小さい入力だけを想定する。
#include <algorithm>
#include <array>
#include <cstddef>
#include <vector>
#include "pj.hpp"

struct Solver {
  int n, k;
  explicit Solver(int n_, int k_) : n(n_), k(k_) {}

  std::vector<char> run(const std::vector<std::array<long long, 4>>& es) {
    std::vector<char> ans;
    ans.reserve(std::size_t(k));
    std::vector<int> col, que;
    col.assign(std::size_t(n), -1);
    for (int t = 0; t < k; ++t) {
      std::vector<std::vector<int>> g;
      g.resize(std::size_t(n));
      bool ok = true;
      for (const auto& e : es) {
        if (!(e[2] <= t && t < e[3])) continue;
        const int u = int(e[0]), v = int(e[1]);
        if (u == v) {
          ok = false;
          break;
        }
        g[u].push_back(v), g[v].push_back(u);
      }
      if (ok) {
        std::fill(col.begin(), col.end(), -1);
        for (int s = 0; s < n && ok; ++s) {
          if (col[s] >= 0) continue;
          col[s] = 0, que.clear(), que.push_back(s);
          for (std::size_t h = 0; h < que.size() && ok; ++h) {
            const int x = que[h];
            for (const int y : g[x]) {
              if (col[y] < 0) col[y] = col[x] ^ 1, que.push_back(y);
              else if (col[y] == col[x]) ok = false;
            }
          }
        }
      }
      ans.push_back(ok ? 1 : 0);
    }
    return ans;
  }
};
