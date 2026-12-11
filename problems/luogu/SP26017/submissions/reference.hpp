#pragma once
#include <algorithm>
#include <array>
#include <cstddef>
#include <vector>

// 期待出力を作る参照実装。φ の線形篩と累積和を作る。
// S(x, y) = Σ_{i <= x, j <= y} gcd(i, j) = Σ_{d <= min(x, y)} φ(d) ⌊x/d⌋ ⌊y/d⌋ を、
// ⌊x/d⌋ と ⌊y/d⌋ が両方変わらない区間ごとにまとめて 10^9+7 で足す。
// 長方形の和は S(i2, j2) - S(i1-1, j2) - S(i2, j1-1) + S(i1-1, j1-1)。
namespace luogu_sp26017_internal {
using u64 = unsigned long long;
constexpr u64 MOD = 1000000007;

inline std::vector<int> totient_table_int(int N) {
  std::vector<int> phi(N + 1), primes;
  std::vector<char> comp(N + 1, 0);
  if (N >= 1) phi[1] = 1;
  for (int i = 2; i <= N; ++i) {
    if (!comp[i]) primes.push_back(i), phi[i] = i - 1;
    for (int p : primes) {
      const long long v = (long long)i * p;
      if (v > N) break;
      comp[v] = 1;
      if (i % p == 0) {
        phi[v] = phi[i] * p;
        break;
      }
      phi[v] = phi[i] * (p - 1);
    }
  }
  return phi;
}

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
}  // namespace luogu_sp26017_internal

inline std::vector<unsigned long long> run(unsigned long long n, unsigned long long m,
                                           const std::vector<std::array<unsigned long long, 4>> &qs) {
  using namespace luogu_sp26017_internal;
  const u64 L = std::max(n, m);
  const std::vector<int> phi = totient_table_int((int)L);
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
