#pragma once
// 愚直解 (pj testdata crosscheck 用)。操作を順に再生し、問いのたびに生きている辺で幅優先探索をする。
// グラフは単純なので、隣接は頂点ごとの集合で持つ。小さい入力だけを想定する。
#include <algorithm>
#include <array>
#include <set>
#include <string>
#include <vector>
#include "pj.hpp"

inline std::string run(int n, const std::vector<std::array<int, 3>> &ops) {
  std::vector<std::set<int>> g(n);
  std::vector<char> vis(n);
  std::vector<int> que;
  int last = 0;
  std::string out;
  for (const auto &e : ops) {
    const int u = e[1] ^ last, v = e[2] ^ last;
    if (e[0] == 0) {
      g[u - 1].insert(v - 1), g[v - 1].insert(u - 1);
    } else if (e[0] == 1) {
      g[u - 1].erase(v - 1), g[v - 1].erase(u - 1);
    } else {
      std::fill(vis.begin(), vis.end(), 0);
      que.clear();
      que.push_back(u - 1), vis[u - 1] = 1;
      for (int h = 0; h < int(que.size()); ++h)
        for (const int y : g[que[h]])
          if (!vis[y]) vis[y] = 1, que.push_back(y);
      const bool connected = vis[v - 1] != 0;
      out += connected ? "Y\n" : "N\n";
      last = connected ? u : v;
    }
  }
  return out;
}
