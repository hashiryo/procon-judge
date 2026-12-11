#pragma once
#include <algorithm>
#include <array>
#include <cstddef>
#include <vector>

#include "neo/base/core/nt/multiplicative_table.hpp"

// NeoLibrary の totient_table で φ の表を作る提出。累積和を取り、
// S(x, y) = Σ_{i <= x, j <= y} gcd(i, j) = Σ_{d <= min(x, y)} φ(d) ⌊x/d⌋ ⌊y/d⌋ を、
// ⌊x/d⌋ と ⌊y/d⌋ が両方変わらない区間ごとにまとめて 10^9+7 で足す。
// 長方形の和は S(i2, j2) - S(i1-1, j2) - S(i2, j1-1) + S(i1-1, j1-1)。
namespace luogu_sp26017_lib {
using u64 = unsigned long long;
constexpr u64 MOD = 1000000007;

inline u64 prefix_sum(u64 x, u64 y, const std::vector<u64> &pre) {
  if (x == 0 || y == 0) return 0;
  const u64 lim = x < y ? x : y;
  u64 ans = 0;
  for (u64 l = 1, r; l <= lim; l = r + 1) {
    const u64 qx = x / l, qy = y / l;
    r = std::min(x / qx, y / qy);
    u64 t = (pre[r] - pre[l - 1]) % MOD;
    t = t * qx % MOD;
    t = t * qy % MOD;
    ans += t;
    if (ans >= MOD) ans -= MOD;
  }
  return ans;
}
}  // namespace luogu_sp26017_lib

inline std::vector<unsigned long long> run(unsigned long long n, unsigned long long m,
                                           const std::vector<std::array<unsigned long long, 4>> &qs) {
  using namespace luogu_sp26017_lib;
  const u64 L = std::max(n, m);
  const std::vector<int> phi = totient_table<int>((int)L);
  std::vector<u64> pre(L + 1);
  for (u64 i = 1; i <= L; ++i) pre[i] = pre[i - 1] + (u64)phi[i];

  std::vector<u64> res;
  res.reserve(qs.size());
  for (const auto &q : qs) {
    const u64 i1 = q[0], j1 = q[1], i2 = q[2], j2 = q[3];
    const u64 s22 = prefix_sum(i2, j2, pre);
    const u64 s12 = prefix_sum(i1 - 1, j2, pre);
    const u64 s21 = prefix_sum(i2, j1 - 1, pre);
    const u64 s11 = prefix_sum(i1 - 1, j1 - 1, pre);
    res.push_back((s22 + 2 * MOD - s12 - s21 + s11) % MOD);
  }
  return res;
}
