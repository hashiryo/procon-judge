#pragma once
// 期待出力を作る参照実装 (ライブラリを読まない)。素直な分枝限定。
// 要素ごとにそれを覆う集合の並びを持ち、覆われていない要素のうち覆える使っていない集合がいちばん少ない
// 要素 (MRV) を選んで、その要素を覆う使っていない集合を 1 つずつ試す。j 番目の集合を試す枝では、
// それより前に試した集合を使えないことにする (同じ選び方を重ねて探さない)。最初の上界は貪欲な被覆で作り、
// 下界は覆われていない要素の数を、使っていない集合が新たに覆える要素の数の最大で割って切り上げたもの。
// ビット列も還元も使わない。
#include <climits>
#include <optional>
#include <vector>

inline std::optional<std::vector<int>> solve(int m, const std::vector<std::vector<int>> &sets) {
  if (m == 0) return std::vector<int>{};
  const int R = (int)sets.size();
  std::vector<std::vector<int>> cover(m);
  for (int i = 0; i < R; ++i)
    for (int e : sets[i]) cover[e].push_back(i);
  for (int e = 0; e < m; ++e)
    if (cover[e].empty()) return std::nullopt;
  // 貪欲な被覆で最初の上界を作る。
  std::vector<char> used(R, 0), cov(m, 0);
  std::vector<int> greedy;
  int rem = m;
  while (rem > 0) {
    int bs = -1, bg = 0;
    for (int s = 0; s < R; ++s) {
      if (used[s]) continue;
      int g = 0;
      for (int e : sets[s])
        if (!cov[e]) ++g;
      if (g > bg) bg = g, bs = s;
    }
    used[bs] = 1;
    for (int e : sets[bs])
      if (!cov[e]) cov[e] = 1, --rem;
    greedy.push_back(bs);
  }
  std::vector<char> avail(R, 1);
  std::vector<int> ccnt(m, 0), chosen, best_sol = greedy;
  int best = (int)greedy.size();
  auto dfs = [&](auto &&self, int c) -> void {
    if (c >= best) return;
    int be = -1, bc = INT_MAX, rem = 0;
    for (int e = 0; e < m; ++e) {
      if (ccnt[e]) continue;
      ++rem;
      int k = 0;
      for (int s : cover[e])
        if (avail[s]) ++k;
      if (k == 0) return;
      if (k < bc) bc = k, be = e;
    }
    if (rem == 0) {
      best = c;
      best_sol = chosen;
      return;
    }
    int maxg = 0;
    for (int s = 0; s < R; ++s) {
      if (!avail[s]) continue;
      int g = 0;
      for (int e : sets[s])
        if (!ccnt[e]) ++g;
      if (g > maxg) maxg = g;
    }
    if (c + (rem + maxg - 1) / maxg >= best) return;
    std::vector<int> cand;
    cand.reserve(bc);
    for (int s : cover[be])
      if (avail[s]) cand.push_back(s);
    for (int s : cand) {
      if (c + 1 >= best) break;
      avail[s] = 0;
      for (int e : sets[s]) ++ccnt[e];
      chosen.push_back(s);
      self(self, c + 1);
      chosen.pop_back();
      for (int e : sets[s]) --ccnt[e];
    }
    for (int s : cand) avail[s] = 1;
  };
  dfs(dfs, 0);
  return best_sol;
}
