#pragma once
#include <algorithm>
#include <array>
#include <cstddef>
#include <vector>

#include "neo/base/core/nt/multiplicative_table.hpp"

// NeoLibrary の mobius_table で μ の表を作る提出。累積和を取り、G(X, Y) =
// Σ_{d <= min(X, Y)} μ(d) ⌊X/d⌋ ⌊Y/d⌋ を、⌊X/d⌋ と ⌊Y/d⌋ が両方変わらない区間ごとにまとめる。
// 各問の答えは G(⌊b/k⌋, ⌊d/k⌋) - G(⌊(a-1)/k⌋, ⌊d/k⌋) - G(⌊b/k⌋, ⌊(c-1)/k⌋) + G(⌊(a-1)/k⌋, ⌊(c-1)/k⌋)。
namespace luogu_p2522_lib {
using u64 = unsigned long long;
using i64 = long long;

inline u64 coprime_pairs(u64 X, u64 Y, const std::vector<int> &M) {
  const u64 lim = X < Y ? X : Y;
  i64 ans = 0;
  for (u64 l = 1, r; l <= lim; l = r + 1) {
    const u64 qx = X / l, qy = Y / l;
    r = std::min(X / qx, Y / qy);
    ans += (i64)(M[r] - M[l - 1]) * (i64)(qx * qy);
  }
  return (u64)ans;
}
}  // namespace luogu_p2522_lib

inline std::vector<unsigned long long> run(
    const std::vector<std::array<unsigned long long, 5>> &qs) {
  using namespace luogu_p2522_lib;
  u64 L = 1;
  for (const auto &q : qs) L = std::max({L, q[1], q[3]});
  std::vector<int> M = mobius_table<int>((int)L);
  for (u64 i = 1; i <= L; ++i) M[i] += M[i - 1];

  std::vector<u64> res(qs.size());
  for (std::size_t i = 0; i < qs.size(); ++i) {
    const u64 a = qs[i][0], b = qs[i][1], c = qs[i][2], d = qs[i][3], k = qs[i][4];
    const u64 v = coprime_pairs(b / k, d / k, M) - coprime_pairs((a - 1) / k, d / k, M)
                  - coprime_pairs(b / k, (c - 1) / k, M)
                  + coprime_pairs((a - 1) / k, (c - 1) / k, M);
    res[i] = v;
  }
  return res;
}
