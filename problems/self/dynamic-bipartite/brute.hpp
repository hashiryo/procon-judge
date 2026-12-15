#pragma once
// 愚直解 (pj testdata crosscheck 用)。操作を順に再生し、問いのたびに生きている辺で幅優先探索をして
// 2 色に塗り、グラフ全体が二部かを出す。自己ループがあればその時点は二部でない。平行辺を受け、
// 同じ端点の辺の削除は最後に足した辺から行う。小さい入力だけを想定する。
#include <algorithm>
#include <array>
#include <cstddef>
#include <map>
#include <utility>
#include <vector>
#include "pj.hpp"

struct Solver {
  int n;
  std::vector<std::pair<int, int>> es;
  std::vector<char> alive;
  std::map<std::pair<int, int>, std::vector<int>> stk;

  explicit Solver(int n_) : n(n_) {}

  bool bipartite() const {
    std::vector<int> col, que;
    col.assign(std::size_t(n), -1);
    std::vector<std::vector<int>> g;
    g.resize(std::size_t(n));
    for (int i = 0; i < int(es.size()); ++i) {
      if (!alive[i]) continue;
      const auto [u, v] = es[i];
      if (u == v) return false;  // 自己ループ
      g[u].push_back(v), g[v].push_back(u);
    }
    for (int s = 0; s < n; ++s) {
      if (col[s] >= 0) continue;
      col[s] = 0, que.clear(), que.push_back(s);
      for (std::size_t h = 0; h < que.size(); ++h) {
        const int x = que[h];
        for (const int y : g[x]) {
          if (col[y] < 0) col[y] = col[x] ^ 1, que.push_back(y);
          else if (col[y] == col[x]) return false;
        }
      }
    }
    return true;
  }

  std::vector<char> run(const std::vector<std::array<long long, 3>>& ops) {
    std::vector<char> ans;
    for (const auto& e : ops) {
      if (e[0] == 0) {
        const int id = int(es.size());
        es.push_back({int(e[1]), int(e[2])});
        alive.push_back(1);
        const int u = int(e[1]), v = int(e[2]);
        stk[{std::min(u, v), std::max(u, v)}].push_back(id);
      } else if (e[0] == 1) {
        const int u = int(e[1]), v = int(e[2]);
        auto it = stk.find({std::min(u, v), std::max(u, v)});
        alive[it->second.back()] = 0;
        it->second.pop_back();
        if (it->second.empty()) stk.erase(it);
      } else {
        ans.push_back(bipartite() ? 1 : 0);
      }
    }
    return ans;
  }
};
