#pragma once
// NeoLibrary の fps.hpp を詰めるための実験。答えは fps:: の同じ名前の関数と同じで、x64 で何が時間を使っているかを、同じ束の値の差で見る。
// 変えたのは次の 3 つ。
//   組み方: exp は 1 段を長さ 2 m の変換 8 本、sqrt は 5.5 本にし、最後の段は長さ m の変換だけで回す。p / f は 1 / f を 1/4 の長さだけ求め、商を 4 つまでの区画に分けて順に求める。
//   作業場: 最初に最後の段の大きさで 1 つだけ取り、どの段もそこで回す。
//   添字の掛け算と割り算: 8 レーンで回す。
// 式は Library Checker の提出 409402 (exp)、409452 (log)、409728 (sqrt) の注釈にあるもので、NeoLibrary の核の口に合わせて書き直した。
#include <algorithm>
#include <cassert>
#include <cstddef>
#include <utility>
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/ntt.hpp"
#include "neo/base/core/convolve/ntt_tree.hpp"
#include "neo/base/core/nt/sqrt_mod.hpp"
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

// 長さ l の区画を count 個並べた作業場。区画どうしは 64 byte ずらし、2 MB の境界から同じ位置に並ばないようにする。
template <class K> struct Area {
 Work<K> buf;
 std::ptrdiff_t pitch;
 Area(int l, int count): buf((std::size_t(l) + 16) * count), pitch(l + 16) {}
 K* operator[](int i) { return buf.data() + pitch * i; }
};
// w[n..l) を 0 にする。後ろ半分が丸ごと空けば、そこは埋めずに l / 2 を返す (核の変換の pad に渡す)。
template <class K> int blank(K* w, int n, int l) {
 const int half= 2 * n <= l ? l / 2 : 0;
 return std::fill(w + n, w + (half ? half : l), K()), half;
}
// w に a の n 項を写し、長さ l の変換に替える。
template <class K> void load_forward(K* w, const K* a, int n, int l) { std::copy(a, a + n, w), Ntt::forward(w, l, blank(w, n, l)); }
// dst = a b + c d (mod x^l - 1) の係数。どれも変換。dst は a か b と同じでもよい。積と逆変換を区画ごとに続けて済ませる。
template <unsigned P> void product_sum(ZMod<P>* dst, const ZMod<P>* a, const ZMod<P>* b, const ZMod<P>* c, const ZMod<P>* d, int l) {
 const auto w= [](const ZMod<P>* x) { return reinterpret_cast<const u32*>(x); };
 u32* const o= reinterpret_cast<u32*>(dst);
 walk<P, false, true>(o, nullptr, l / 8, 0, 0, [&](int i, int count) { leaf_mul<P, false>(o, w(a), w(b), l / 8, i, count), leaf_mul<P, true>(o, w(c), w(d), l / 8, i, count); });
}

// 1 / f の先頭 n 項を g[0..n) に書く。G と T は作業場で、n 以上の 2 冪の長さ。
template <class K> void inv_to(const K* f, int nf, int n, K* g, K* G, K* T) {
 const K c0= f[0].inv();
 for (int i= 0; i < std::min(n, BASE); ++i) {
  K s= i ? K() : K(1);
  for (int j= 1; j <= std::min(i, nf - 1); ++j) s-= f[j] * g[i - j];
  g[i]= s * c0;
 }
 for (int m= BASE; m < n; m*= 2) {
  const int l= 2 * m, c= std::min(m, n - m), nt= std::min(nf, m + c);
  load_forward(G, g, m, l);
  std::copy(f, f + nt, T), Ntt::times(T, G, l, blank(T, nt, l)), std::copy(T + m, T + m + c, T);  // (f g)[m, m + c)
  int s= l;
  if (4 * c <= l) {  // 伸ばす項が少ない最後の段は、g を c 項で切って短い変換で回す
   for (s= 16; s < 2 * c;) s*= 2;
   load_forward(G, g, c, s);
  }
  Ntt::times(T, G, s, blank(T, c, s), s / 2);
  for (int i= 0; i < c; ++i) g[m + i]= -T[i];
 }
}
template <unsigned P> std::vector<ZMod<P>> inv(const std::vector<ZMod<P>>& f, int n) {
 std::vector<ZMod<P>> g(n);
 int l= 2 * BASE;
 while (l < n) l*= 2;
 Area<ZMod<P>> w(l, 2);
 return inv_to(f.data(), int(f.size()), n, g.data(), w[0], w[1]), g;
}

// p / f の先頭 n 項を q[0..n) に書く (n > 2 BASE)。区画の長さを k (n / 4 以上の 2 冪) とすると、区画は 3 つか 4 つになる。
// W[t] を f の (t - 1) k 次から 2 k 項の変換、Q[i] を商の区画 i の変換とすると、f q の区画 j は Σ_{i<j} W[j - i] Q[i] の後ろ半分に出る。
// W[3] は Q[0] としか掛けないので、区画 3 のための和は W[3] の場所に貯める。
template <unsigned P> void div_to(const ZMod<P>* p, int np, const ZMod<P>* f, int nf, int n, ZMod<P>* q) {
 using Z= ZMod<P>;
 int k= BASE;
 while (4 * k < n) k*= 2;
 const int B= (n + k - 1) / k, l= 2 * k;
 Area<Z> w(l, 6);
 Z *H= w[0], *W1= w[1], *W2= w[2], *W3= w[3], *Q= w[4], *R= w[5];
 inv_to(f, std::min(nf, k), k, W1, H, H + k), load_forward(H, W1, k, l);
 for (int t= 1; t < B; ++t) {
  const int lo= std::min(nf, (t - 1) * k);
  load_forward(w[t], f + lo, std::min(nf - lo, l), l);
 }
 // 区画 j の残り p - f q を x の先頭に作り、1 / f を掛けて商にする。
 const auto solve= [&](Z* x, int j) {
  const int lo= j * k, c= std::min(k, n - lo), e= std::clamp(np - lo, 0, c);
  if (j == 0) std::copy(p, p + e, x), std::fill(x + e, x + k, Z());
  else {
   for (int i= 0; i < e; ++i) x[i]= p[lo + i] - x[k + i];
   for (int i= e; i < c; ++i) x[i]= -x[k + i];
  }
  Ntt::times(x, H, l, k, k), std::copy(x, x + c, q + lo);
  if (j + 1 < B) Ntt::forward(x, l, k);
 };
 solve(Q, 0);
 Ntt::product(R, W1, Q, l), solve(R, 1);
 if (B == 4) Ntt::mul(W3, W3, Q, l), Ntt::template mul<true>(W3, W2, R, l);
 product_sum(R, W1, R, W2, Q, l), solve(R, 2);
 if (B == 4) Ntt::template mul<true>(W3, W1, R, l), Ntt::inverse(W3, l), solve(W3, 3);
}
template <unsigned P> std::vector<ZMod<P>> div(const std::vector<ZMod<P>>& p, const std::vector<ZMod<P>>& f, int n) {
 if (n <= 2 * BASE) return fps::div<Ntt>(p, f, n);
 std::vector<ZMod<P>> q(n);
 return div_to(p.data(), int(p.size()), f.data(), int(f.size()), n, q.data()), q;
}
template <unsigned P> std::vector<ZMod<P>> log(const std::vector<ZMod<P>>& f, int n) {
 if (n <= 2 * BASE) return fps::log<Ntt>(f, n);
 const int nf= std::min(int(f.size()), n);
 std::vector<ZMod<P>> g(n);
 mul_index<P>(g.data(), f.data(), nf, 0);
 return div_to(g.data(), nf, f.data(), nf, n, g.data()), div_index<P>(g.data() + 1, n - 1, 1), g;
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
 Area<Z> buf(len / 2, 6);
 Z *h= buf[0], *H= buf[1], *G= buf[2], *w= G + len + 16;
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
 if (more) product_sum(w, A, R, G, h, m), std::copy(w + q, w + c, g + m + q);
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
 Work<Z> q(m);
 mul_index<P>(q.data(), f.data() + v, nf, 0), div_to(q.data(), nf, f.data() + v, nf, m, q.data());  // θ log f は、f の定数倍で変わらない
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

// f の先頭 n 項の平方根。無ければ空。段の初めに、s は m 項、h = 1 / s は m / 2 項まで分かっていて、H は h の長さ m の変換。
template <unsigned P> std::vector<ZMod<P>> sqrt(const std::vector<ZMod<P>>& f, int n) {
 using Z= ZMod<P>;
 int v= 0;
 while (v < int(f.size()) && f[v] == Z()) ++v;
 const int half= v / 2, N= n - half;
 if (v == int(f.size()) || v % 2 || N <= 2 * BASE) return fps::sqrt<Ntt>(f, n);
 const long long r= sqrt_mod(f[v].val(), P);
 if (r < 0) return {};
 const int nu= std::min(N, int(f.size()) - v);
 const Z *u= f.data() + v, c0= Z(r).inv(), i2= Z(2).inv();
 std::vector<Z> ans(n);
 Z* s= ans.data() + half;
 int len= 2 * BASE;
 while (len < N) len*= 2;
 Area<Z> buf(len / 2, 4);
 Z *h= buf[0], *H= buf[1], *S= buf[2], *w= buf[3];  // H は長さ len / 2 まで、h は len / 4 まで使う
 int m= BASE;
 s[0]= Z(r);
 for (int i= 1; i < m; ++i) {
  Z x= i < nu ? u[i] : Z();
  for (int j= 1; j < i; ++j) x-= s[j] * s[i - j];
  s[i]= x * i2 * c0;
 }
 for (int i= 0; i < m / 2; ++i) {
  Z x= i ? Z() : Z(1);
  for (int j= 1; j <= i; ++j) x-= s[j] * h[i - j];
  h[i]= x * c0;
 }
 load_forward(H, h, m / 2, m);
 // w = (u - s^2)[m, m + c) / 2。s^2 の先頭 m 項は u なので、mod x^m - 1 の積から引けば残る。
 const auto residual= [&](int c) {
  Ntt::product(w, S, S, m);
  for (int i= 0; i < c; ++i) w[i]= ((m + i < nu ? u[m + i] : Z()) - w[i] + (i < nu ? u[i] : Z())) * i2;
 };
 for (; 2 * m < N; m*= 2) {
  const int q= m / 2;
  load_forward(S, s, m, m);
  Ntt::product(w, S, H, m), std::copy(w + q, w + m, w), Ntt::times(w, H, m, q, q);
  for (int i= 0; i < q; ++i) h[q + i]= -w[i];
  residual(m), load_forward(H, h, m, 2 * m), Ntt::times(w, H, 2 * m, m, m), std::copy(w, w + m, s + m);
 }
 const int q= m / 2, c= N - m, c0q= std::min(c, q);
 load_forward(S, s, m, m), residual(c);
 std::copy(w, w + c0q, h), Ntt::times(h, H, m, blank(h, c0q, m), q), std::copy(h, h + c0q, s + m);
 if (c > q) {
  Ntt::forward(h, m, q), Ntt::product(h, h, S, m);
  for (int i= q; i < c; ++i) h[i - q]= w[i] - h[i];
  Ntt::times(h, H, m, blank(h, c - q, m), q), std::copy(h, h + (c - q), s + m + q);
 }
 return ans;
}

// 核の 1 本あたりの値を測るための、長さ l の順変換、積と逆変換、順変換と積と逆変換。
template <int op> void repeat_op(int l, int times) {
 using Z= ZMod<998244353>;
 static Area<Z> w(l, 2);
 static const bool ready= [&] {
  for (int i= 0; i < l; ++i) w[0][i]= w[1][i]= Z(i + 1);
  return true;
 }();
 for (int t= 0; ready && t < times; ++t) {
  if constexpr (op == 0) Ntt::forward(w[0], l);
  if constexpr (op == 1) Ntt::product(w[0], w[0], w[1], l);
  if constexpr (op == 2) Ntt::times(w[0], w[1], l);
 }
}
}  // namespace fps_blocks
