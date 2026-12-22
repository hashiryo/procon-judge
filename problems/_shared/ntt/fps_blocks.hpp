#pragma once
// NeoLibrary の fps.hpp を詰めるための実験。答えは fps:: の同じ名前の関数と同じで、x64 で何が時間を使っているかを、同じ束の値の差で見る。
//   vec::exp、vec::log: 変換の組み方は fps.hpp のままで、添字の掛け算と割り算だけを 8 レーンで回す。
//   exp、log、div、pow、divmod: 変換の組み方も変える。exp は 1 段を長さ 2 m の変換 8 本にし、最後の段は長さ m の変換だけで回す。div は 1 / f を 1/4 の長さだけ求め、商を 4 つまでの区画に分けて順に求める。
// 式は Library Checker の提出 409402 (exp) と 409452 (log) の注釈にあるもので、NeoLibrary の核の口に合わせて書き直した。
#include <algorithm>
#include <cassert>
#include <utility>
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/ntt.hpp"
#include "neo/base/core/convolve/ntt_tree.hpp"
#include "neo/base/core/poly/fps.hpp"
#include "neo/base/core/poly/poly_divmod_fast.hpp"
#include "neo/base/core/util/alloc.hpp"

namespace fps_blocks {
using namespace neo_ntt_avx2_internal;
template <class T> using Work= std::vector<T, alloc_internal::AllocNoInit<T>>;
constexpr int BASE= fps::fps_internal::BASE;

// 続いた 8 個の添字を、Montgomery の表現で数える。
template <unsigned P> struct Counter {
 V i, up, down;
 explicit Counter(unsigned first): up(vsplat<P>(smont<P>(8))), down(vsplat<P>(P - smont<P>(8))) {
  u32 t[8];
  for (int j= 0; j < 8; ++j) t[j]= smont<P>(first + j);
  i= vload<P>(t);
 }
 void next() { i= vcanon<P>(vplus<P>(i, up)); }
 void prev() { i= vcanon<P>(vplus<P>(i, down)); }
};
// 端の 8 個に満たない所も読み書きする。
template <unsigned P> V load_some(const ZMod<P>* a, int n) {
 u32 t[8]= {};
 if (n >= 8) return vload<P>(reinterpret_cast<const u32*>(a));
 return std::copy(a, a + n, reinterpret_cast<ZMod<P>*>(t)), vload<P>(t);
}
template <unsigned P> void store_some(ZMod<P>* a, int n, V x) {
 u32 t[8];
 if (n >= 8) return vstore<P>(reinterpret_cast<u32*>(a), x);
 vstore<P>(t, x), std::copy(t, t + n, reinterpret_cast<u32*>(a));
}
// out[i] = a[i] (first + i)
template <unsigned P> void mul_index(ZMod<P>* out, const ZMod<P>* a, int n, unsigned first) {
 Counter<P> c(first);
 for (int i= 0; i < n; i+= 8, c.next()) store_some<P>(out + i, n - i, vcanon<P>(vmul<P>(load_some<P>(a + i, n - i), c.i)));
}
// a[i] = a[i] / (first + i)。first >= 1。2048 個ずつ、32 本の列の積を前から作り、逆元 1 つから後ろ向きに戻す。
template <unsigned P> void div_index(ZMod<P>* a, int n, unsigned first) {
 constexpr int B= 256;
 Counter<P> c(first);
 for (; n > 0; n-= 8 * B, a+= 8 * B) {
  const int k= std::min(B, (n + 7) / 8);
  V pre[B], z[4];
  for (V& x: z) x= vsplat<P>(1);
  for (int j= 0; j < k; ++j, c.next()) pre[j]= z[j & 3], z[j & 3]= vcanon<P>(vmul<P>(z[j & 3], c.i));
  u32 s[32], t[33];
  for (int j= 0; j < 4; ++j) vstore<P>(s + 8 * j, z[j]);
  t[0]= 1;
  for (int j= 0; j < 32; ++j) t[j + 1]= smul<P>(t[j], s[j]);
  u32 u= u32(u64(spow<P>(t[32], P - 2)) * mc<P>::r2 % P);
  for (int j= 32; j--;) {
   const u32 x= smul<P>(t[j], u);
   u= smul<P>(s[j], u), s[j]= x;
  }
  for (int j= 0; j < 4; ++j) z[j]= vload<P>(s + 8 * j);  // R^2 / (列の積)
  const V last= c.i;
  for (int j= k; j--;) {
   c.prev();
   const V iv= vcanon<P>(vmul<P>(z[j & 3], pre[j]));  // R / 添字
   z[j & 3]= vmul<P>(z[j & 3], c.i);
   store_some<P>(a + 8 * j, n - 8 * j, vcanon<P>(vmul<P>(load_some<P>(a + 8 * j, n - 8 * j), iv)));
  }
  c.i= last;
 }
}

// p / f の先頭 n 項を q[0..n) に書く。区画の長さを k (n / 4 以上の 2 冪) として、長さ 2 k の変換だけで回す。
template <unsigned P> void div_to(const ZMod<P>* p, int np, const ZMod<P>* f, int nf, int n, ZMod<P>* q) {
 using Z= ZMod<P>;
 int k= BASE;
 while (4 * k < n) k*= 2;
 const int B= (n + k - 1) / k, l= 2 * k, pitch= l + 16;
 Work<Z> buf(std::size_t(pitch) * (2 * B));
 Z *H= buf.data(), *T= H + pitch, *W= T, *Q= T + std::ptrdiff_t(pitch) * (B - 1);  // W[t] は t >= 1、Q[i] は i + 1 番目に置く
 const std::vector<Z> h= fps::inv<Ntt>(std::vector<Z>(f, f + std::min(nf, k)), std::min(k, n));
 std::copy(h.begin(), h.end(), H), std::fill(H + h.size(), H + k, Z()), Ntt::forward(H, l, k);
 const auto part= [](const Z* a, int na, int lo, int hi, Z* out) {  // a[lo, hi)。足りない所は 0
  const int e= std::clamp(na, lo, hi);
  std::copy(a + std::min(lo, na), a + std::min(e, na), out), std::fill(out + (e - lo), out + (hi - lo), Z());
 };
 for (int j= 0; j < B; ++j) {
  const int lo= j * k, c= std::min(k, n - lo);
  if (j == 0) part(p, np, 0, k, T);
  else {
   Z *w= W + std::ptrdiff_t(pitch) * j, *y= Q + std::ptrdiff_t(pitch) * j;
   part(f, nf, lo - k, lo + k, w), Ntt::forward(w, l);
   std::copy(q + lo - k, q + lo, y), Ntt::forward(y, l, k);
   Ntt::mul(T, W + pitch, y, l);
   for (int i= 1; i < j; ++i) Ntt::mul<true>(T, W + std::ptrdiff_t(pitch) * (i + 1), Q + std::ptrdiff_t(pitch) * (j - i), l);
   Ntt::inverse(T, l);
   for (int i= 0; i < k; ++i) T[i]= (lo + i < np ? p[lo + i] : Z()) - T[k + i];
  }
  Ntt::times(T, H, l, k, k), std::copy(T, T + c, q + lo);
 }
}
template <unsigned P> std::vector<ZMod<P>> div(const std::vector<ZMod<P>>& p, const std::vector<ZMod<P>>& f, int n) {
 if (n <= 2 * BASE) return fps::div<Ntt>(p, f, n);
 std::vector<ZMod<P>> q(n);
 return div_to(p.data(), int(p.size()), f.data(), int(f.size()), n, q.data()), q;
}
template <unsigned P> std::vector<ZMod<P>> log(const std::vector<ZMod<P>>& f, int n) {
 if (n <= 2 * BASE) return fps::log<Ntt>(f, n);
 const int nf= std::min(int(f.size()), n);
 Work<ZMod<P>> d(nf);
 mul_index<P>(d.data(), f.data(), nf, 0);
 std::vector<ZMod<P>> g(n);
 return div_to(d.data(), nf, f.data(), nf, n, g.data()), div_index<P>(g.data() + 1, n - 1, 1), g;
}

// θ f = d (n 項) の f の exp を g[0..n) に書く。
// 段の初めに、g は m 項、h = 1 / g は m / 2 項まで分かっていて、H は h の長さ m の変換。
template <unsigned P> void exp_to(const ZMod<P>* d, int n, ZMod<P>* g) {
 using Z= ZMod<P>;
 using Tree= NttTree<Ntt>;
 Z iv[BASE], s;
 g[0]= Z(1);
 for (int i= 1; i < std::min(n, BASE); ++i) {
  s= Z();
  for (int j= 1; j <= i; ++j) s+= d[j] * g[i - j];
  g[i]= s * (iv[i]= Z(i).inv());
 }
 if (n <= BASE) return;
 int len= 2 * BASE;
 while (len < n) len*= 2;
 Work<Z> buf(3 * std::size_t(len) + 64);
 Z *h= buf.data(), *H= h + len / 2 + 16, *G= H + len / 2 + 16, *w= G + len + 16;
 int m= BASE;
 for (int i= 0; i < m / 2; ++i) {
  s= i ? Z() : Z(1);
  for (int j= 1; j <= i; ++j) s-= g[j] * h[i - j];
  h[i]= s;
 }
 std::copy(h, h + m / 2, H), Ntt::forward(H, m, m / 2);
 // w[i] = (d[m + i] - d[i] + t[i]) / (m + i)。t = h (g の先頭 m 項と d の先頭 m 項の積を mod x^m - 1 で取ったもの) の先頭。
 const auto correct= [&](Z* t, int c) {
  for (int i= 0; i < c; ++i) t[i]+= d[m + i] - d[i];
  div_index<P>(t, c, m);
 };
 for (; 2 * m < n; m*= 2) {
  const int q= m / 2;
  std::copy(g, g + m, G), Ntt::forward(G, m);
  Ntt::product(w, G, H, m), std::copy(w + q, w + m, w), Ntt::times(w, H, m, q, q);  // e = (g h)[q, m) と、h e
  for (int i= 0; i < q; ++i) h[q + i]= -w[i];
  std::copy(d, d + m, w + m), Ntt::forward(w + m, m), Ntt::mul(w + m, w + m, G, m), Tree::doubling(w, w + m, m);
  std::copy(h, h + m, H), Ntt::forward(H, 2 * m, m), Ntt::product(w, w, H, 2 * m, m);
  correct(w, m);
  Tree::forward_upper(G + m, g, m), Ntt::times(w, G, 2 * m, m, m), std::copy(w, w + m, g + m);
 }
 // 最後の段。g と h を前半 (q 項) と後半に分け、長さ m の変換だけで回す。c <= q なら、前半だけで足りる。
 const int q= m / 2, c= n - m, c0= std::min(c, q);
 const bool more= c > q;
 Z *A= G + m, *R= w + m;  // A は g の m 項の変換。G には g の q 項の変換がある
 if (m == BASE) std::copy(g, g + q, G), Ntt::forward(G, m, q);
 std::copy(g, g + m, A), Ntt::forward(A, m);
 std::copy(d, d + m, w), Ntt::times(w, A, m);                 // r
 if (more) Ntt::product(h, A, H, m), std::copy(h + q, h + m, h), Ntt::forward(h, m, q);  // e
 std::copy(w, w + q, R), Ntt::forward(R, m, q);              // r の前半
 if (more) {
  Ntt::product(h, h, R, m, q);
  for (int i= 0; i < q; ++i) h[i]= w[q + i] - h[i];
  Ntt::times(h, H, m, q, q);
 }
 Ntt::product(R, R, H, m, more ? 0 : q);
 for (int i= q; i < c; ++i) R[i]+= h[i - q];
 correct(R, c);
 if (more) std::fill(h, h + q, Z()), std::copy(R + q, R + c, h + q), std::fill(h + c, h + m, Z()), Ntt::forward(h, m);
 std::fill(R + c0, R + q, Z()), Ntt::forward(R, m, q);
 if (more) Ntt::mul(w, A, R, m), Ntt::mul<true>(w, G, h, m), Ntt::inverse(w, m), std::copy(w + q, w + c, g + m + q);
 Ntt::product(R, R, G, m, q), std::copy(R, R + c0, g + m);
}
template <unsigned P> std::vector<ZMod<P>> exp(const std::vector<ZMod<P>>& f, int n) {
 const int nf= std::min(int(f.size()), n);
 Work<ZMod<P>> d(n);
 mul_index<P>(d.data(), f.data(), nf, 0), std::fill(d.begin() + nf, d.end(), ZMod<P>());
 std::vector<ZMod<P>> g(n);
 return exp_to(d.data(), n, g.data()), g;
}
template <unsigned P> std::vector<ZMod<P>> pow(const std::vector<ZMod<P>>& f, unsigned long long k, int n) {
 using Z= ZMod<P>;
 std::vector<Z> g(n);
 if (k == 0) return g[0]= Z(1), g;
 int v= 0;
 while (v < int(f.size()) && f[v] == Z()) ++v;
 if (v == int(f.size()) || (v > 0 && k > (unsigned long long)(n - 1) / v)) return g;
 const int sk= v * int(k), m= n - sk, nf= std::min(int(f.size()) - v, m);
 if (m <= 2 * BASE) return fps::pow<Ntt>(f, k, n);
 Work<Z> d(nf), q(m);
 mul_index<P>(d.data(), f.data() + v, nf, 0), div_to(d.data(), nf, f.data() + v, nf, m, q.data());  // θ log f は、f の定数倍で変わらない
 const auto kk= Z(k).fixed(), ck= Z(f[v]).pow(k).fixed();
 for (Z& x: q) x= x * kk;
 exp_to(q.data(), m, g.data() + sk);
 for (int i= sk; i < n; ++i) g[i]= g[i] * ck;
 return g;
}

// a = q b + r (deg r < deg b)。a と b の先頭の係数は 0 でないこと。
// 余りの次数は d = deg b 未満なので、a - q b を x^L - 1 で割った余りが分かれば、d <= L なら r そのものになる。
// d が 2 冪 L の半分を超え、a が L + 1 項以下なら、長さ L / 2 の積 2 回で求める。1 回は x^{L/2} - 1 で割った余り、もう 1 回は r の L / 2 次から上で、b の窓と q の積から取る。
template <unsigned P> std::pair<std::vector<ZMod<P>>, std::vector<ZMod<P>>> divmod(const std::vector<ZMod<P>>& a, const std::vector<ZMod<P>>& b) {
 using Z= ZMod<P>;
 const int n= int(a.size()), m= int(b.size()), d= m - 1, k= n - d;
 if (k <= 2 * BASE) return poly_divmod_fast<Ntt>(a, b);
 const int nf= std::min(m, k);
 std::vector<Z> q(k), r(d);
 {
  Work<Z> ar(k), br(nf);
  std::reverse_copy(a.end() - k, a.end(), ar.begin()), std::reverse_copy(b.end() - nf, b.end(), br.begin());
  div_to(ar.data(), k, br.data(), nf, k, q.data()), std::reverse(q.begin(), q.end());
 }
 if (d == 0) return {std::move(q), std::move(r)};
 int L= 32;
 while (L < d) L*= 2;
 const bool split= d > L / 2 && n - 1 <= L && k <= L / 2;
 if (split) L/= 2;
 Work<Z> buf(3 * std::size_t(L) + 32);
 Z *Q= buf.data(), *B= Q + L + 16, *C= B + L + 16;
 const auto fold= [L](const Z* s, int len, Z* t) {
  std::copy(s, s + std::min(len, L), t), std::fill(t + std::min(len, L), t + L, Z());
  for (int i= L; i < len; i+= L)
   for (int j= 0, e= std::min(L, len - i); j < e; ++j) t[j]+= s[i + j];
 };
 fold(q.data(), k, Q), Ntt::forward(Q, L), fold(b.data(), m, B), Ntt::times(B, Q, L), fold(a.data(), n, C);
 if (split) {
  const int s= L - k + 1;
  Work<Z> D(L);
  fold(b.data() + s, d - s, D.data()), Ntt::times(D.data(), Q, L);
  for (int i= L; i < d; ++i) r[i]= a[i] - D[i - s], C[i - L]-= r[i];
 }
 for (int i= 0; i < std::min(d, L); ++i) r[i]= C[i] - B[i];
 while (!r.empty() && r.back() == Z()) r.pop_back();
 return {std::move(q), std::move(r)};
}

// fps.hpp と同じ組み方で、添字の掛け算と割り算だけを 8 レーンにしたもの。
namespace vec {
template <unsigned P> std::vector<ZMod<P>> log(const std::vector<ZMod<P>>& f, int n) {
 std::vector<ZMod<P>> d(std::min(int(f.size()), n));
 mul_index<P>(d.data(), f.data(), int(d.size()), 0);
 std::vector<ZMod<P>> g= fps::div<Ntt>(d, f, n);
 return div_index<P>(g.data() + 1, n - 1, 1), g;
}
template <unsigned P> std::vector<ZMod<P>> exp(const std::vector<ZMod<P>>& f, int n) {
 using namespace fps::fps_internal;
 using K= ZMod<P>;
 if (n <= BASE) return fps::exp<Ntt>(f, n);
 std::vector<K> g(n), h(n), d(n);
 mul_index<P>(d.data(), f.data(), std::min(int(f.size()), n), 0);
 g[0]= K(1);
 for (int i= 1; i < BASE; ++i) g[i]= dot(d, g, i, 1, i) * K(i).inv();
 small_div({K(1)}, g, K(1), BASE, h);
 Spectrum<Ntt, K> G, H, T;
 G.assign(g.data(), BASE, 2 * BASE);
 for (int m= BASE;; m*= 2) {
  const int m2= std::min(2 * m, n), l= 2 * m, c= m2 - m;
  if (m2 < n || !short_head(c, l)) H.assign(h.data(), m, l);
  T.assign(d.data(), m, m);
  K* t= const_cast<K*>(T.product(T, G, m, 0, c));
  // t - θ g
  Counter<P> k(0);
  for (int i= 0; i < c; i+= 8, k.next()) {
   const V x= load_some<P>(t + i, c - i), y= vcanon<P>(vmul<P>(load_some<P>(g.data() + i, c - i), k.i));
   store_some<P>(t + i, c - i, vcanon<P>(vplus<P>(x, _mm256_sub_epi32(vsplat<P>(P), y))));
  }
  t= const_cast<K*>(head(T, t, c, H, h.data(), l));
  for (int i= 0; i < c; ++i) g[m + i]= d[m + i] + t[i];
  div_index<P>(g.data() + m, c, m);
  const K* u= head(T, g.data() + m, c, G, g.data(), l);
  std::copy(u, u + c, g.begin() + m);
  if (m2 == n) return g;
  G.assign(g.data(), l, 2 * l), extend_inv(T, T.product(G, H, l, m, l), H, m, l, h);
 }
}
}  // namespace vec
}  // namespace fps_blocks
