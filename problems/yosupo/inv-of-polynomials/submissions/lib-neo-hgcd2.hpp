#pragma once
// 試作: half-gcd の拡張 gcd (problems/_shared/hgcd/poly_extgcd_fast.hpp) を既定の核で回す。
// 409589 の組み立て (次数 k の jump を倍々に再帰、下の段は学校式、行列の積は変換) を、
// poly_extgcd の口 (d, x, y) のまま使う。
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/ntt.hpp"
#include "neo/base/core/convolve/crt.hpp"
#include "_shared/hgcd/poly_extgcd_fast.hpp"

struct Solver {
 using Z= ZMod<998244353>;
 std::vector<Z> f, g, x, y, d;

 Solver(const std::vector<i64>& a, const std::vector<i64>& b): f(a.size()), g(b.size()) {
  for (size_t i= 0; i < a.size(); ++i) f[i]= Z::raw((unsigned)a[i]);
  for (size_t i= 0; i < b.size(); ++i) g[i]= Z::raw((unsigned)b[i]);
 }

 void run() { d= poly_extgcd_fast(f, g, x, y); }

 bool impossible() const { return d.size() != 1; }

 std::vector<i64> answer() const {
  if (d.size() != 1 || x.empty()) return {};
  const Z id0= d[0].inv();
  std::vector<i64> r(x.size());
  for (size_t i= 0; i < x.size(); ++i) r[i]= (x[i] * id0).val();
  return r;
 }
};
