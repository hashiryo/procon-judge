#pragma once
// lib-neo-leaf に、x の幅が 8 以下の 3 段を列ごとの変換で回す作りを足した試作。
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "_shared/ntt/leaf/compose_col.hpp"

namespace ref {
// 32 項以下は Horner の形で求める。
template <class K> std::vector<K> compose(const std::vector<K>& f, const std::vector<K>& g, int n) {
 std::vector<K> r(n);
 for (int i= n; i--;) {
  std::vector<K> t(n);
  for (int a= 0; a < n; ++a)
   for (int b= 0; a + b < n; ++b) t[a + b]+= r[a] * g[b];
  t[0]+= f[i], r= t;
 }
 return r;
}
}  // namespace ref

struct Solver {
 using Z= ZMod<998244353>;
 int n;
 std::vector<Z> f, g;
 std::vector<i64> out;

 Solver(const std::vector<i64>& a, const std::vector<i64>& b): n(int(a.size())), f(a.size()), g(b.size()) {
  for (size_t i= 0; i < a.size(); ++i) f[i]= Z::raw((unsigned)a[i]);
  for (size_t i= 0; i < b.size(); ++i) g[i]= Z::raw((unsigned)b[i]);
 }

 void run() {
  int levels= 0;
  while ((1 << levels) < n) ++levels;
  const std::vector<Z> r= levels < 6 ? ref::compose(f, g, n) : compose_col::compose(f, g, n, levels);
  out.resize(n);
  for (int i= 0; i < n; ++i) out[i]= r[i].val();
 }

 std::vector<i64> coeffs() const { return out; }
};
