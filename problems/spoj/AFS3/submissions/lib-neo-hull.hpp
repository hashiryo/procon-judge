#pragma once
#include <cassert>
#include <cmath>
#include <vector>
// 約数の和の総和 Σ_{i<=n} σ(i) = Σ_{x<=n} x⌊n/x⌋ を、xy <= n の格子点を重み x で数える
// 凸包法で O(n^{1/3} log n) に求める。凸包を Stern–Brocot 木の中央値でたどる形は
// neo/algo/count/nt/divisor_count_sum.hpp の写しで、台形ごとの重みつきの和だけを足す
// (Min_25「格子点の数え上げの高速化」2018 の S_1(n) の形)。
//
// 領域を x <= x1 = ⌊√n⌋ と x > x1 に分け、後者を x と y の入れ替えで前者の形に直すと、
//   Σσ(n) = x1·T(x1) + Σ_{x<=x1, y>x1, xy<=n} (x+y)
// になる (T は三角数)。x <= x0 = ⌊(2n)^{1/3}⌋ の部分は ⌊n/x⌋ を 1 つずつ足し、
// x0 < x <= x1 の部分は格子点の凸包の辺ごとの台形でまとめる。台形 (x, y) -> (x+dx, y-dy)
// の列 x+i (i = 1..dx) の高さは h_i = y - ⌊i·dy/dx⌋ なので、
//   Σ_i (x+i)·h_i       = y·(dx·x + dx(dx+1)/2) - x·F0 - F1
//   Σ_i h_i(h_i-1)/2    = (dx·y² - 2y·F0 + F2 - dx·y + F0) / 2
//   F0 = Σ ⌊i·dy/dx⌋、F1 = Σ i·⌊i·dy/dx⌋、F2 = Σ ⌊i·dy/dx⌋²
// を足す。凸包は x0 < x <= x1 の部分だけをたどる。
//
// F0, F1, F2 は、中央値 m = u+v を作るときに、隣どうしの方向 (u = (a,c) が浅い方、
// v = (b,d) が深い方、ad - bc = 1) から
//   F0(m) = F0(u) + F0(v) + b·c
//   F1(m) = F1(u) + F1(v) + a·F0(v) + c·(b(b+1)/2 + a·b)
//   F2(m) = F2(u) + F2(v) + 2c·F0(v) + c²·b
// で O(1) に出す。v = (0,1) のときは u = (1,c) に限るので、m = (1,c+1) の値を直に置く。
// スタックに (dx, dy, F0, F1, F2) を積むので、台形 1 つあたりの手間は O(1)。
// 統合の式は小さい (a,c) と (b,d) の全組で総当たりに、値は n <= 30000 の総当たり、
// 10^8、10^10、10^12 の O(√n)、10^18 の既知の値 (Σσ = 822467033424113219363487627735401433)、
// 2^63-1 の O(√n) と一致した。2^63-1 で 0.49 秒 (手元の M2)。
// - 座標 y と傾きの差 dy は符号付きで持つ。y - dy が負になる場面があり、その点は曲線の
//   内側として扱う。u64 で持つと回り込んで、内側のループが止まらない。
// - x·y、dx·y、dx·dy の比較と積は 128 bit で取る。Σσ は 2^63-1 で 7.0×10^37 になり、
//   u128 に収まる。
namespace afs3_hull {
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
struct Dir {
  u64 dx, dy;
  u128 f0, f1, f2;  // Σ⌊i·dy/dx⌋, Σ i·⌊i·dy/dx⌋, Σ⌊i·dy/dx⌋² (i = 1..dx)
};
// u が浅い方 (a·d - b·c = 1)、v が深い方。v = (0,1) なら u = (1,c)。
[[gnu::always_inline]] inline Dir mediant(const Dir &u, const Dir &v) {
  Dir m{u.dx + v.dx, u.dy + v.dy, 0, 0, 0};
  if (v.dx == 0) {
    const u64 c = u.dy + 1;
    m.f0 = m.f1 = c;
    m.f2 = (u128)c * c;
    return m;
  }
  m.f0 = u.f0 + v.f0 + (u128)v.dx * u.dy;
  m.f1 = u.f1 + v.f1 + (u128)u.dx * v.f0 + (u128)u.dy * (tri(v.dx) + (u128)u.dx * v.dx);
  m.f2 = u.f2 + v.f2 + 2 * (u128)u.dy * v.f0 + (u128)u.dy * u.dy * v.dx;
  return m;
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
    std::vector<Dir> st;
    st.push_back({1, 0, 0, 0, 0});
    st.push_back({0, 1, 0, 0, 0});
    u64 x = x0;
    i64 y = (i64)(n / x0) + 1;
    while (true) {
      Dir d1 = st.back();
      st.pop_back();
      while (x + d1.dx <= x1 && !(y - (i64)d1.dy < 0 || (u128)(x + d1.dx) * (u64)(y - (i64)d1.dy) <= n)) {
        assert(d1.dx >= 1);
        hx += (u128)y * ((u128)d1.dx * x + (u128)d1.dx * (d1.dx + 1) / 2) - (u128)x * d1.f0 - d1.f1;
        hy += ((u128)d1.dx * y * y - 2 * (u128)y * d1.f0 + d1.f2 - (u128)d1.dx * y + d1.f0) / 2;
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
        const Dir m = mediant(d1, d2);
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
    r[i] = afs3_hull::sigma_sum(ns[i]) - afs3_hull::tri(ns[i]);
  return r;
}
