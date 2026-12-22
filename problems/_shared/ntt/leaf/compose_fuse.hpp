#pragma once
// 試作：compose_col.hpp の Kronecker の段で、葉の積を変換のタイルの中で済ませる版。
// x の幅が 8 以下の段を、x の係数ごとの (y についての) 1 次元の変換で回す版。
#include "_shared/ntt/leaf/compose_leaf.hpp"
namespace compose_fuse {
using compose_leaf::Buf;
template <unsigned P> std::vector<ZMod<P>> compose(const std::vector<ZMod<P>>& f, const std::vector<ZMod<P>>& g, int n, int T, int cap= 8) {
 using K= ZMod<P>;
 namespace N= ntt_internal;
 const int m= 1 << T, l= 4 * m;
 int C= 0;  // 列ごとに回す段の数 (幅 2^C, ..., 2)
 while ((2 << C) <= cap && (2 * m >> (C + 1)) >= 128) ++C;
 const int S= T - C;  // Kronecker の段の数
 Buf<K> qs(std::size_t(S) * l), r(l), u(2 * m), w(2 * m);
 // 列の段 c (幅 L = 2^c) の変換 q_1, ..., q_{L-1} (長さ 2m / L) を col[c] に置く。
 std::vector<Buf<K>> col(C + 1);
 K* q= qs.data();
 std::fill(q, q + l, K());
 q[0]= K(1);
 for (int i= 0; i < n && i < int(g.size()); ++i) q[2 * m + i]= -g[i];
 for (int s= 0; s < S; ++s, q+= l) {
  const int L= m >> s, h= L / 2;
  if (s + 1 == S && !C) {
   N::fwd_raw<P>(q, l, L);
   break;
  }
  K* v= s + 1 < S ? q + l : w.data();
  N::fwd_graeffe_raw<P>(v, q, l, L);
  N::inv_raw<P>(v, 2 * m, h);
  if (s + 1 == S) break;
  std::copy(v, v + h, v + 2 * m), std::fill(v + 2 * m + h, v + l, K());
  v[2 * m]-= K(1);
  std::fill(v, v + L, K()), v[0]= K(1);
  for (int y= L; y < 2 * m; y+= L) std::fill(v + y + h, v + y + L, K());
 }
 // w は歩幅 2^(C+1) に係数 q_k(y) を並べたもの。上端 (y = 行の数) は y = 0 に巻き付いている。
 for (int c= C, st= 2 << C; c > 0; --c) {
  const int L= 1 << c, len= 2 * m / L, Y= len / 2;
  col[c]= Buf<K>(std::size_t(L) * len);
  for (int k= 1; k < L; ++k) {
   K* a= &col[c][std::size_t(k) * len];
   a[0]= K();
   for (int y= 1; y < Y; ++y) a[y]= w[y * st + k];
   a[Y]= w[k], std::fill(a + Y + 1, a + len, K());
  }
  if (c > 1) {  // 次の段の係数 2 q_{2k} + Σ (-1)^j q_i q_j
   for (int k= 1; k < L / 2; ++k)
    for (int y= 0; y < len; ++y) w[y * L + k]= y <= Y ? col[c][std::size_t(2 * k) * len + y] * K(2) : K();
  }
  for (int k= 1; k < L; ++k) N::fwd_raw<P>(&col[c][std::size_t(k) * len], len);
  for (int k= 1; k < L / 2; ++k) {
   // Σ_{i + j = 2 k} (-1)^j q_i q_j。i < j の組は 2 回現れる。
   K* t= r.data();
   std::fill(t, t + len, K());
   for (int i= 1; i <= k; ++i) {
    N::mul_raw<false, P>(t + len, &col[c][std::size_t(i) * len], &col[c][std::size_t(2 * k - i) * len], len);
    const K e= K(i == k ? 1 : 2) * K((i & 1) ? -1 : 1);
    for (int y= 0; y < len; ++y) t[y]+= t[len + y] * e;
   }
   N::inv_raw<P>(t, len);
   for (int y= 0; y < len; ++y) w[y * L + k]+= t[y];
  }
  st= L;
 }
 // 転置。
 Buf<K> pc(2 * m);  // 列の並び [k][y]
 for (int y= 0; y < m; ++y) pc[y]= m - 1 - y < n && m - 1 - y < int(f.size()) ? f[m - 1 - y] : K();
 for (int c= 1; c <= C; ++c) {
  const int L= 1 << c, len= 2 * m / L, Y= len / 2;
  // pc は L/2 本、長さ len。
  Buf<K>& nx= w;  // L 本、長さ Y
  for (int k= 0; k < L; k+= 2) std::copy(&pc[std::size_t(k / 2) * len + Y], &pc[std::size_t(k / 2) * len] + len, &nx[std::size_t(k) * Y]);
  for (int i= 0; i < L / 2; ++i) N::fwd_raw<P>(&pc[std::size_t(i) * len], len);
  for (int k= 1; k < L; ++k) {
   K* t= r.data();
   bool first= true;
   for (int i= 0; 2 * i < k; ++i) {
    const K *a= &pc[std::size_t(i) * len], *b= &col[c][std::size_t(k - 2 * i) * len];
    if (first) N::mul_raw<false, P>(t, a, b, len);
    else N::mul_raw<true, P>(t, a, b, len);
    first= false;
   }
   N::inv_raw<P>(t, len);
   K* o= &nx[std::size_t(k) * Y];
   if (k & 1) for (int y= 0; y < Y; ++y) o[y]= -t[Y + y];
   else for (int y= 0; y < Y; ++y) o[y]+= t[Y + y];
  }
  std::swap(pc, w);
 }
 if (!S) return {};
 {
  const int L= 1 << C, Y= m / L;
  std::fill(u.begin(), u.end(), K());
  for (int k= 0; k < L; ++k) for (int y= 0; y < Y; ++y) u[y * 2 * L + k]= pc[std::size_t(k) * Y + y];
 }
 q= qs.data() + std::size_t(S - 1) * l;
 for (int s= S - 1;; --s, q-= l) {
  const int L= m >> s;
  N::fwd_raw<P>(u.data(), 2 * m, L / 2);
  N::inv_graeffe_up_raw<P>(r.data(), u.data(), q, l, L);
  if (s == 0) break;
  for (int y= 0; y < 2 * m; y+= 2 * L) std::copy(&r[2 * m + y], &r[2 * m + y] + L, &u[y]), std::fill(&u[y] + L, &u[y] + 2 * L, K());
 }
 return {r.begin() + 2 * m, r.begin() + 2 * m + n};
}
}
