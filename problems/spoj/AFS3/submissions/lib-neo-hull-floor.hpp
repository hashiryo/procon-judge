#pragma once
#include <cassert>
#include <cmath>
#include <vector>
#include "neo/algo/count/nt/floor_sum.hpp"
// 重みつきの凸包法の最初の版 (local/runs/20261210-1654-neo-divsumplan/plan.md の 2.1 節)。
// 凸包のたどり方と台形の式は lib-neo-hull.hpp と同じで、台形ごとの
//   F0 = Σ⌊i·dy/dx⌋、F1 = Σ i·⌊i·dy/dx⌋、F2 = Σ⌊i·dy/dx⌋²  (i = 1..dx)
// を、NeoLibrary の FloorSumPower で 1 台形ずつ出す。
//   FloorSumPower<u128, 1, 2>::solve(dx, dy, dy, dx, 1, 2) は
//   Σ_{j=0}^{dx-1} j^a·⌊(dy·j + dy)/dx⌋^b の表を返すので、
//   F0 = t[0][1]、F1 = t[1][1] + t[0][1]、F2 = t[0][2] になる。
// 値は lib-neo-hull.hpp と同じ (2^63-1 の O(√n) と 10^18 の既知の値に一致) だが、
// 1 台形あたり O(log) の割り算が付くので 2^63-1 で 40 秒ほどかかる (手元の M2)。
// 10 秒の制限には収まらない。台形 1 つの式の確認と、速い版との比に使う。
namespace afs3_hull_floor {
using u64 = unsigned long long;
using i64 = long long;
using i128 = __int128;
using u128 = unsigned __int128;
[[gnu::always_inline]] inline u64 isqrt(u64 n) {
  u64 r = (u64)std::sqrt((double)n);
  while ((u128)r * r > n) --r;
  while ((u128)(r + 1) * (r + 1) <= n) ++r;
  return r;
}
[[gnu::always_inline]] inline u64 icbrt(u64 n) {
  u64 r = (u64)std::cbrt((double)n);
  while ((u128)r * r * r > n) --r;
  while ((u128)(r + 1) * (r + 1) * (r + 1) <= n) ++r;
  return r;
}
[[gnu::always_inline]] inline u128 tri(u64 a) { return (u128)a * (a + 1) / 2; }
// 台形の重みつきの和。h_i = y - ⌊i·dy/dx⌋ (i = 1..dx)。
[[gnu::always_inline]] inline void trapezoid(u128 &hx, u128 &hy, u64 x, u64 y, u64 dx, u64 dy) {
  assert(dx >= 1);
  assert((u128)dy * dx < ((u128)1 << 64));  // FloorSumPower の前提 a(n-1)+b < 2^64
  const auto t = FloorSumPower<u128, 1, 2>::solve(dx, dy, dy, dx, 1, 2);
  const u128 f0 = t[0][1], f1 = t[1][1] + t[0][1], f2 = t[0][2];
  hx += (u128)y * ((u128)dx * x + (u128)dx * (dx + 1) / 2) - (u128)x * f0 - f1;
  hy += ((u128)dx * y * y - 2 * (u128)y * f0 + f2 - (u128)dx * y + f0) / 2;
}
// Σ_{i<=n} σ(i)。0 <= n < 2^63。
inline u128 sigma_sum(u64 n) {
  assert(n < (1ull << 63));
  if (n == 0) return 0;
  const u64 x1 = isqrt(n), x0 = icbrt(2 * n);
  u128 direct = 0;
  for (u64 x = 1; x <= x0; ++x) {
    const u64 q = n / x;
    if (q > x1) direct += (u128)(q - x1) * x + tri(q) - tri(x1);
  }
  u128 hx = 0, hy = 0;
  if (x0 < x1) {
    struct Dir {
      u64 dx, dy;
    };
    std::vector<Dir> st;
    st.push_back({1, 0});
    st.push_back({0, 1});
    u64 x = x0;
    i64 y = (i64)(n / x0) + 1;
    while (true) {
      Dir d1 = st.back();
      st.pop_back();
      while (x + d1.dx <= x1 && !(y - (i64)d1.dy < 0 || (u128)(x + d1.dx) * (u64)(y - (i64)d1.dy) <= n)) {
        trapezoid(hx, hy, x, (u64)y, d1.dx, d1.dy);
        x += d1.dx;
        y -= (i64)d1.dy;
      }
      if (y == 0) break;
      Dir d2 = d1;
      while (!st.empty()) {
        d1 = st.back();
        if (x + d1.dx <= x1 && !(y - (i64)d1.dy < 0 || (u128)(x + d1.dx) * (u64)(y - (i64)d1.dy) <= n)) break;
        st.pop_back();
        d2 = d1;
      }
      if (st.empty()) break;
      while (true) {
        const Dir m{d1.dx + d2.dx, d1.dy + d2.dy};
        const i64 yy = y - (i64)m.dy;
        if (x + m.dx <= x1 && !(yy < 0 || (u128)(x + m.dx) * (u64)yy <= n)) {
          d1 = m;
          st.push_back(m);
        } else {
          if (x + m.dx > x1 || (yy >= 0 && (i128)d1.dx * yy <= (i128)d1.dy * (x + m.dx))) break;
          d2 = m;
        }
      }
    }
  }
  const u128 hull = hx + hy - (u128)(x1 + 1) * (tri(x1) - tri(x0)) - (u128)(x1 - x0) * tri(x1);
  return (u128)x1 * tri(x1) + direct + hull;
}
}
inline std::vector<unsigned __int128> run(const std::vector<unsigned long long> &ns) {
  std::vector<unsigned __int128> r(ns.size());
  for (std::size_t i = 0; i < ns.size(); ++i)
    r[i] = afs3_hull_floor::sigma_sum(ns[i]) - afs3_hull_floor::tri(ns[i]);
  return r;
}
