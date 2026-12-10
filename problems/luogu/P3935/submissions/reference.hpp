#pragma once
#include <cmath>
#include <vector>
// 期待出力を作る参照実装。gbroxey の "Convex Hulls for Fast Sums" (2025) の凸包法を
// 自己完結で写したもので、ライブラリは読まない。r <= 1.6×10^14 で 128 bit を使う。
// n <= 3000 のすべてと 10^4、10^5、10^6 を O(n) の愚直と、10^12 までを O(√n) と、
// 10^15、10^17、10^18、2^63-1 を 2 つの方法が一致した既知の値と比べて一致した。
namespace p3935_ref {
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
[[gnu::always_inline]] inline u128 trapezoid(i64 y0, u64 dx, u64 dy) {
  u128 r = (u128)(dx + 1) * (u64)(y0 - (i64)dy);
  r += (u128)(dx + 1) * (dy + 1) / 2 + 1;
  r -= (u64)y0 + 1;
  return r;
}
// (x0, y0) を左上として、x <= x1 で曲線の内側の格子点を、凸包の辺ごとの台形で数える。
template <class Inside, class Prune>
inline u128 convex_lattice_count(u64 x0, i64 y0, u64 x1, const Inside &inside, const Prune &prune) {
  struct Dir {
    u64 dx, dy;
  };
  std::vector<Dir> st;
  st.push_back({1, 0});
  st.push_back({0, 1});
  u64 x = x0;
  i64 y = y0;
  u128 res = 0;
  while (true) {
    Dir d1 = st.back();
    st.pop_back();
    while (x + d1.dx <= x1 && !inside(x + d1.dx, y - (i64)d1.dy)) {
      res += trapezoid(y, d1.dx, d1.dy) - 1;
      x += d1.dx;
      y -= (i64)d1.dy;
    }
    if (y == 0) break;
    Dir d2 = d1;
    while (!st.empty()) {
      d1 = st.back();
      if (x + d1.dx <= x1 && !inside(x + d1.dx, y - (i64)d1.dy)) break;
      st.pop_back();
      d2 = d1;
    }
    if (st.empty()) break;
    while (true) {
      const Dir m{d1.dx + d2.dx, d1.dy + d2.dy};
      if (x + m.dx <= x1 && !inside(x + m.dx, y - (i64)m.dy)) {
        d1 = m;
        st.push_back(m);
      } else {
        if (x + m.dx > x1 || prune(x + m.dx, y - (i64)m.dy, d1.dx, d1.dy)) break;
        d2 = m;
      }
    }
  }
  return res;
}
}
// n 以下の約数関数の和 D(n) = Σ_{k<=n} ⌊n/k⌋。0 <= n < 2^63。
inline unsigned __int128 p3935_divsum(unsigned long long n) {
  using namespace p3935_ref;
  if (n == 0) return 0;
  const u64 x1 = isqrt(n), x0 = icbrt(2 * n), y0 = n / x0;
  const auto inside = [n](u64 x, i64 y) { return y < 0 || (u128)x * (u64)y <= n; };
  const auto prune = [](u64 x, i64 y, u64 dx, u64 dy) { return (i128)dx * y <= (i128)dy * x; };
  u128 c = convex_lattice_count(x0, (i64)y0 + 1, x1, inside, prune);
  for (u64 i = 1; i <= x0; ++i) c += (u128)(n / i) + 1;
  c -= x1;
  return 2 * c - (u128)x1 * x1;
}
// Σ_{i=l}^{r} d(i) を 998244353 で割った余り。1 <= l <= r。
inline unsigned long long run(unsigned long long l, unsigned long long r) {
  using namespace p3935_ref;
  const u128 dr = p3935_divsum(r), dl = p3935_divsum(l - 1);
  return (unsigned long long)((dr - dl) % 998244353);
}
