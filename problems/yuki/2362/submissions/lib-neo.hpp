#pragma once
#include <array>
#include <cstddef>
#include <vector>

#include "neo/algo/count/nt/floor_sum.hpp"

// NeoLibrary の floor_sum.hpp の FloorSumPower (万能欧幾里得) を使う提出。
// A_i = (i X + Y) mod M の転倒数は、gcd(X, M) = 1 のとき
//   inv = Σ_{i<j} (q_j - q_i) - Σ_{d=1}^{N-1} (N-d) ⌊dX/M⌋,  q_i = ⌊(iX+Y)/M⌋
// になる。i < j の組で、q_j - q_i は区間の wrap の数で、⌊dX/M⌋ との差がちょうど
// A_i > A_j の判定になる (d = j - i)。右辺は i の 1 次と floor の 1 乗の重みつきの和なので、
// FloorSumPower 1 回で Σq、Σi q が出せる。
// gcd(X, M) = 1 でないときは、X と M と Y を gcd で割って A_i = g S_i + (Y mod g)、
// S_i = (i x + q) mod m に直す。S は周期 m で、1 周期の中の値はすべて異なる。N = k m + r の
// ときは、k 個の完全な周期とr 個の部分で数える。
namespace yuki2362_lib {
using u64 = unsigned long long;
using u128 = unsigned __int128;
using FSP = FloorSumPower<u128, 1, 1>;

[[gnu::always_inline]] inline u64 gcd_u64(u64 a, u64 b) {
  while (b) {
    const u64 t = a % b;
    a = b, b = t;
  }
  return a;
}

// gcd(x, m) = 1、1 <= n <= m のときの転倒数。
inline u128 inv_coprime(u64 n, u64 m, u64 x, u64 y) {
  if (n <= 1) return 0;
  const auto t1 = FSP::solve(n, x, y, m, 1, 1);  // Σq_i, Σ i q_i
  const u128 s1 = 2 * t1[1][1] - (u128)(n - 1) * t1[0][1];
  const auto t2 = FSP::solve(n, x, 0, m, 1, 1);  // Σ⌊dX/M⌋, Σ d⌊dX/M⌋
  const u128 s2 = (u128)n * t2[0][1] - t2[1][1];
  return s1 - s2;
}

inline u64 solve_one(u64 N, u64 M, u64 X, u64 Y) {
  if (N <= 1 || X == 0) return 0;
  const u64 g = gcd_u64(X, M);
  const u64 x = X / g, m = M / g, q = Y / g;
  const u64 k = N / m, r = N % m;
  u128 total = 0;
  if (k) {
    // 完全な周期 k 個の内側と、周期どうしの間。周期どうしは、位置の組のうち値が大きい方が
    // 先に来る組がちょうど m(m-1)/2 個ある。
    total = (u128)k * inv_coprime(m, m, x, q) + (u128)(m * (m - 1) / 2) * ((u128)k * (k - 1) / 2);
  }
  if (r) {
    total += inv_coprime(r, m, x, q);
    if (k) {
      // 部分の周期と、その前の完全な周期との間。Σ_{v<r} S_v = x r(r-1)/2 + q r - m Σ⌊(i x+q)/m⌋。
      const auto t = FSP::solve(r, x, q, m, 1, 1);
      const u128 pref = (u128)x * r * (r - 1) / 2 + (u128)q * r - (u128)m * t[0][1];
      total += (u128)k * ((u128)r * (m - 1) - pref);
    }
  }
  return (u64)total;
}
}  // namespace yuki2362_lib

inline std::vector<unsigned long long> run(const std::vector<std::array<unsigned long long, 4>>& qs) {
  using namespace yuki2362_lib;
  std::vector<u64> res(qs.size());
  for (std::size_t i = 0; i < qs.size(); ++i) res[i] = solve_one(qs[i][0], qs[i][1], qs[i][2], qs[i][3]);
  return res;
}
