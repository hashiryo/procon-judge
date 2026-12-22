#pragma once
// 試作：合成と、合成の逆の power projection を、葉の Graeffe の積で回す。
// 段の並びは x が下位の Kronecker 置換で、最後まで並べ替えない。空きの列 (x の桁上がりを防ぐ所) は変換の上の段で飛ばす。
#include <algorithm>
#include <cassert>
#include <vector>
#include "neo/base/core/util/alloc.hpp"
#include "_shared/ntt/leaf/simd.hpp"
namespace compose_leaf {
template <class K> using Buf= std::vector<K, alloc_internal::AllocNoInit<K>>;
template <unsigned P> std::vector<ZMod<P>> compose(const std::vector<ZMod<P>>& f, const std::vector<ZMod<P>>& g, int n, int T) {
 using K= ZMod<P>;
 namespace N= ntt_internal;
 const int m= 1 << T, l= 4 * m;
 Buf<K> qs(std::size_t(T) * l), r(l), u(2 * m);
 K* q= qs.data();
 std::fill(q, q + l, K());
 q[0]= K(1);
 for (int i= 0; i < n && i < int(g.size()); ++i) q[2 * m + i]= -g[i];
 for (int s= 0;; ++s, q+= l) {
  N::fwd_raw<P>(q, l, m >> s);
  if (s + 1 == T) break;
  K* v= q + l;
  N::graeffe_raw<0, P>(v, q, q, l);
  N::inv_raw<P>(v, 2 * m, m >> (s + 1));
  const int L= m >> s, h= L / 2;  // v は歩幅 L、x は L/2 未満だけ使う
  std::copy(v, v + h, v + 2 * m), std::fill(v + 2 * m + h, v + l, K());
  v[2 * m]-= K(1);
  std::fill(v, v + L, K()), v[0]= K(1);
  for (int y= L; y < 2 * m; y+= L) std::fill(v + y + h, v + y + L, K());
 }
 std::fill(u.begin(), u.end(), K());
 for (int i= 0; i < m && i < n && i < int(f.size()); ++i) u[2 * (m - 1 - i)]= f[i];
 for (int s= T - 1;; --s, q-= l) {
  N::fwd_raw<P>(u.data(), 2 * m, m >> (s + 1));
  N::graeffe_up_raw<P>(r.data(), u.data(), q, l);
  N::inv_raw<P>(r.data(), l, m >> s);
  if (s == 0) break;
  const int L= m >> s;  // r は歩幅 2 L、x は L 未満だけ使う
  for (int y= 0; y < 2 * m; y+= 2 * L) std::copy(&r[2 * m + y], &r[2 * m + y] + L, &u[y]), std::fill(&u[y] + L, &u[y] + 2 * L, K());
 }
 return {r.begin() + 2 * m, r.begin() + 2 * m + n};
}
// [x^k] f(x)^i (i = 0, ..., n)。f(0) = 0、n <= k。
template <unsigned P> std::vector<ZMod<P>> pow_coef(const std::vector<ZMod<P>>& f, int k, int n) {
 using K= ZMod<P>;
 namespace N= ntt_internal;
 int T= 0;
 while ((1 << T) <= k) ++T;
 const int m= 1 << T, l= 4 * m;
 Buf<K> p(l), q(l);
 std::fill(p.begin(), p.end(), K()), std::fill(q.begin(), q.end(), K());
 p[m - 1 - k]= K(1), q[0]= K(1);
 for (int i= 0; i <= k && i < int(f.size()); ++i) q[2 * m + i]= -f[i];
 for (int s= 0;; ++s) {
  N::fwd_raw<P>(p.data(), l, m >> s), N::fwd_raw<P>(q.data(), l, m >> s);
  N::graeffe_raw<1, P>(p.data(), p.data(), q.data(), l);
  N::inv_raw<P>(p.data(), 2 * m, m >> (s + 1));
  if (s + 1 == T) break;
  N::graeffe_raw<0, P>(q.data(), q.data(), q.data(), l);
  N::inv_raw<P>(q.data(), 2 * m, m >> (s + 1));
  const int L= m >> s, h= L / 2;
  std::copy(&q[0], &q[0] + h, &q[2 * m]), std::fill(&q[2 * m] + h, &q[0] + l, K());
  q[2 * m]-= K(1);
  std::fill(&q[0], &q[0] + L, K()), q[0]= K(1);
  for (int y= L; y < 2 * m; y+= L) std::fill(&q[y] + h, &q[y] + L, K());
  for (int y= 0; y < 2 * m; y+= L) std::fill(&p[y] + h, &p[y] + L, K());
  std::fill(&p[2 * m], &p[0] + l, K());
 }
 std::vector<K> res(n + 1);
 for (int i= 0; i <= n; ++i) res[i]= p[2 * i];
 return res;
}
}
