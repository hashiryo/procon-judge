#pragma once
// 期待出力を作る参照実装 (ライブラリを読まない)。素直な分枝限定。
// 閉近傍 N[v] (v と v の隣の頂点) を作り、まだ支配されていない頂点のうち、支配できる使っていない頂点が
// いちばん少ない頂点 (MRV) を選んで、その頂点を支配できる使っていない頂点を 1 つずつ試す。j 番目の頂点を
// 試す枝では、それより前に試した頂点を使えないことにする (同じ選び方を重ねて探さない)。最初の上界は
// 貪欲な支配集合で作り、下界は支配されていない頂点の数を、使っていない頂点が新たに支配できる頂点の数の
// 最大で割って切り上げたもの。自己ループは無視し、多重辺は 1 本と同じにする。ビット列も還元も使わない。
#include <algorithm>
#include <climits>
#include <utility>
#include <vector>

inline std::vector<int> solve(int n, const std::vector<std::pair<int, int>> &edges) {
  if (n == 0) return {};
  std::vector<std::vector<int>> nv(n);
  for (int v = 0; v < n; ++v) nv[v].push_back(v);
  for (auto [u, v] : edges) {
    if (u == v) continue;
    nv[u].push_back(v);
    nv[v].push_back(u);
  }
  for (auto &a : nv) {
    std::sort(a.begin(), a.end());
    a.erase(std::unique(a.begin(), a.end()), a.end());
  }
  std::vector<std::vector<int>> cover(n);
  for (int v = 0; v < n; ++v)
    for (int x : nv[v]) cover[x].push_back(v);
  // 貪欲な支配集合で最初の上界を作る。
  std::vector<char> used(n, 0), dom(n, 0);
  std::vector<int> greedy;
  int rem = n;
  while (rem > 0) {
    int bv = -1, bg = 0;
    for (int v = 0; v < n; ++v) {
      if (used[v]) continue;
      int g = 0;
      for (int x : nv[v])
        if (!dom[x]) ++g;
      if (g > bg) bg = g, bv = v;
    }
    used[bv] = 1;
    for (int x : nv[bv])
      if (!dom[x]) dom[x] = 1, --rem;
    greedy.push_back(bv);
  }
  std::vector<char> avail(n, 1);
  std::vector<int> ccnt(n, 0), chosen, best_sol = greedy;
  int best = (int)greedy.size();
  auto dfs = [&](auto &&self, int c) -> void {
    if (c >= best) return;
    int be = -1, bc = INT_MAX, rem = 0;
    for (int x = 0; x < n; ++x) {
      if (ccnt[x]) continue;
      ++rem;
      int k = 0;
      for (int v : cover[x])
        if (avail[v]) ++k;
      if (k == 0) return;
      if (k < bc) bc = k, be = x;
    }
    if (rem == 0) {
      best = c;
      best_sol = chosen;
      return;
    }
    int maxg = 0;
    for (int v = 0; v < n; ++v) {
      if (!avail[v]) continue;
      int g = 0;
      for (int x : nv[v])
        if (!ccnt[x]) ++g;
      if (g > maxg) maxg = g;
    }
    if (c + (rem + maxg - 1) / maxg >= best) return;
    std::vector<int> cand;
    cand.reserve(bc);
    for (int v : cover[be])
      if (avail[v]) cand.push_back(v);
    for (int v : cand) {
      if (c + 1 >= best) break;
      avail[v] = 0;
      for (int x : nv[v]) ++ccnt[x];
      chosen.push_back(v);
      self(self, c + 1);
      chosen.pop_back();
      for (int x : nv[v]) --ccnt[x];
    }
    for (int v : cand) avail[v] = 1;
  };
  dfs(dfs, 0);
  return best_sol;
}
