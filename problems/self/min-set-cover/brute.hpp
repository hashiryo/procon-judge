#pragma once
// pj testdata crosscheck の愚直解。集合の部分集合をすべて試し、すべての要素を覆うもののうち、集合の数が
// いちばん少ないものを返す。小さい入力 (seed 1000 以上、m <= 64、R <= 16) だけを想定する。
#include <cassert>
#include <cstdint>
#include <optional>
#include <vector>

inline std::optional<std::vector<int>> solve(int m, const std::vector<std::vector<int>> &sets) {
  const int R = (int)sets.size();
  assert(m <= 64 && R <= 16);
  if (m == 0) return std::vector<int>{};
  std::vector<unsigned long long> sm(R, 0);
  for (int i = 0; i < R; ++i)
    for (int e : sets[i]) {
      assert(0 <= e && e < m);
      sm[i] |= 1ull << e;
    }
  const unsigned long long full = m == 64 ? ~0ull : ((1ull << m) - 1);
  const int lim = 1 << R;
  std::vector<unsigned long long> cov(lim, 0);
  int best = -1, best_mask = 0;
  for (int mask = 1; mask < lim; ++mask) {
    int b = __builtin_ctz((unsigned)mask);
    cov[mask] = cov[mask ^ (1 << b)] | sm[b];
    if (cov[mask] == full) {
      int cnt = __builtin_popcount((unsigned)mask);
      if (best < 0 || cnt < best) best = cnt, best_mask = mask;
    }
  }
  if (best < 0) return std::nullopt;
  std::vector<int> res;
  for (int i = 0; i < R; ++i)
    if (best_mask >> i & 1) res.push_back(i);
  return res;
}
