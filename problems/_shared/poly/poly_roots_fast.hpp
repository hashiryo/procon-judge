#pragma once
// 多項式の根 (NTT の核の上、実験版)。素数 p を法とする 0 でない多項式 f の根を、重複なしで返す。
// Cantor–Zassenhaus: h = x^{(p-1)/2} mod f から gcd(f, h - 1) と gcd(f, h + 1) で平方剰余と
// そうでない根に分け、それぞれを乱択の (x + a)^{(p-1)/2} の gcd で 1 次まで割る。
// f を法とする剰余は Barrett の形 (rev(f)^{-1} を 1 回だけ fps::inv で作り、積の下半分 2 回)。
// 積も割り算も核の convolve_range と poly_divmod_fast の上なので、次数 N で O(M(N) log p)。
// 冪の段は指数の最上位 bit から回す (64 段を回さない)。2 次の因子は判別式の平方根で直接解く。
#include <algorithm>
#include <cassert>
#include <utility>
#include <vector>
#include "neo/base/core/convolve/convolve.hpp"
#include "neo/base/core/nt/sqrt_mod.hpp"
#include "neo/base/core/poly/fps.hpp"
#include "neo/base/core/poly/poly_divmod_fast.hpp"

namespace poly_roots_fast_internal {
using u32= unsigned;
using u64= unsigned long long;

template <class K> void trim(std::vector<K>& a) {
 while (!a.empty() && a.back() == K()) a.pop_back();
}

// 積の先頭 len 項。len は |a| + |b| - 1 までに切る。
template <class Conv, class K> std::vector<K> mul_low(const std::vector<K>& a, const std::vector<K>& b, int len) {
 const int n= int(a.size()), m= int(b.size());
 if (!n || !m || len <= 0) return {};
 len= std::min(len, n + m - 1);
 std::vector<K> c(len);
 convolve_range<Conv>(a.data(), n, b.data(), m, 0, len, c.data());
 return c;
}

// gcd (monic)。割り算は fast。
template <class Conv, class K> std::vector<K> gcd_fast(std::vector<K> a, std::vector<K> b) {
 trim(a), trim(b);
 while (!b.empty()) {
  std::vector<K> r= poly_divmod_fast<Conv>(a, b).second;
  a= std::move(b), b= std::move(r), trim(b);
 }
 if (!a.empty()) {
  const K il= a.back().inv();
  for (auto& x: a) x*= il;
 }
 return a;
}

// monic な f (次数 N >= 1) を法とする剰余環。
template <class Conv, class K> struct ModF {
 std::vector<K> f, inv_rev;  // inv_rev = rev(f)^{-1} mod x^{N-1}
 int N;
 explicit ModF(std::vector<K> f_): f(std::move(f_)), N(int(f.size()) - 1) {
  assert(N >= 1);
  const int L= std::max(N - 1, 1);
  std::vector<K> rv(f.rbegin(), f.rend());  // 定数項 1 の冪級数
  inv_rev= fps::inv<Conv>(rv, L);
 }
 std::vector<K> reduce(std::vector<K> c) const {
  trim(c);
  if (int(c.size()) <= N) return c;
  const int dc= int(c.size()) - 1, L= dc - N + 1;  // 商の項数
  std::vector<K> cr(L);
  for (int i= 0; i < L; ++i) cr[i]= c[dc - i];
  std::vector<K> qr= mul_low<Conv, K>(cr, inv_rev, L);
  qr.resize(L), std::reverse(qr.begin(), qr.end());
  const std::vector<K> qf= mul_low<Conv, K>(qr, f, N);
  std::vector<K> r(N);
  for (int k= 0; k < N; ++k) r[k]= c[k] - (k < int(qf.size()) ? qf[k] : K());
  trim(r);
  return r;
 }
 // a (x + s) mod f
 std::vector<K> mul_linear(const std::vector<K>& a, K s) const {
  std::vector<K> r(a.size() + 1, K());
  for (size_t i= 0; i < a.size(); ++i) r[i + 1]+= a[i], r[i]+= a[i] * s;
  return reduce(std::move(r));
 }
 // (x + s)^e mod f
 std::vector<K> pow_linear(K s, u64 e) const {
  std::vector<K> r(1, K(1));
  if (e == 0) return r;
  int top= 63;
  while (!(e >> top & 1)) --top;
  for (int b= top; b >= 0; --b) {
   r= reduce(convolve<Conv>(r, r));
   if (e >> b & 1) r= mul_linear(r, s);
  }
  return r;
 }
};

struct Rng {
 u64 x= 88172645463325252ull;
 u64 operator()() { return x^= x << 7, x^= x >> 9; }
};

// g (monic、根はすべて 1 次で相異なる) を 1 次に割る。dg >= 2 で呼ぶ。
template <class Conv, class K> void split(const std::vector<K>& g, std::vector<K>& roots, Rng& rng) {
 const int dg= int(g.size()) - 1;
 if (dg <= 0) return;
 if (dg == 1) return roots.push_back(-g[0]), void();
 if (dg == 2) {  // x^2 + b x + c は判別式の平方根で直接解く (2 乗の段を回さない)
  const K b= g[1], c= g[0];
  const long long s= sqrt_mod((b * b - K(4) * c).val(), K::mod());
  assert(s >= 0);
  const K iv2= K(2).inv(), sr= K((unsigned long long)s);
  roots.push_back((-b + sr) * iv2);
  roots.push_back((-b - sr) * iv2);
  return;
 }
 const ModF<Conv, K> mf(g);
 const u64 e= (u64(K::mod()) - 1) / 2;
 while (true) {
  std::vector<K> h= mf.pow_linear(K(rng() % K::mod()), e);
  h[0]-= K(1), trim(h);  // h - 1
  std::vector<K> d= gcd_fast<Conv, K>(g, h);
  const int dd= int(d.size()) - 1;
  if (0 < dd && dd < dg) {
   std::vector<K> q= poly_divmod_fast<Conv>(g, d).first;
   split<Conv, K>(d, roots, rng);
   split<Conv, K>(q, roots, rng);
   return;
  }
 }
}
}  // namespace poly_roots_fast_internal

// f の根 (重複なし)。f が 0 なら空。K は素数体の元で、mod() が使えること。
template <class Conv= convolve_internal::Auto, class K>
std::vector<K> poly_roots_fast(std::vector<K> f) {
 using namespace poly_roots_fast_internal;
 trim(f);
 std::vector<K> roots;
 if (f.size() <= 1) return roots;
 int z= 0;
 while (f[z] == K()) ++z;
 if (z) roots.push_back(K()), f.erase(f.begin(), f.begin() + z);
 trim(f);
 if (f.size() <= 1) return roots;
 const u32 M= K::mod();
 if (M == 2) {  // 残りの根は 1 だけがありうる
  K s(0);
  for (auto& x: f) s+= x;
  if (s == K()) roots.push_back(K(1));
  return roots;
 }
 const K il= f.back().inv();
 for (auto& x: f) x*= il;
 const ModF<Conv, K> mf(f);
 std::vector<K> h= mf.pow_linear(K(), (u64(M) - 1) / 2);  // x^{(p-1)/2} mod f
 std::vector<K> h1= h, hm= h;
 h1[0]-= K(1), hm[0]+= K(1);
 trim(h1), trim(hm);
 Rng rng;
 split<Conv, K>(gcd_fast<Conv, K>(f, h1), roots, rng);
 split<Conv, K>(gcd_fast<Conv, K>(f, hm), roots, rng);
 return roots;
}
