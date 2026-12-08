#pragma once
// 試作: 1/f mod g の形 (x の係数だけ) の half-gcd (problems/_shared/hgcd/poly_extgcd_fast.hpp の poly_extgcd_x)。
// 行列の 1 行目だけを作るので、poly_extgcd の形 (d, x, y) より軽い。問題は x しか出さないので、こちらで測れる。
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/ntt.hpp"
#include "neo/base/core/convolve/crt.hpp"
#include "_shared/hgcd/poly_extgcd_fast.hpp"

struct Solver {
 using Z= ZMod<998244353>;
 std::vector<Z> f, g, x, d;

 Solver(const std::vector<i64>& a, const std::vector<i64>& b): f(a.size()), g(b.size()) {
  for (size_t i= 0; i < a.size(); ++i) f[i]= Z::raw((unsigned)a[i]);
  for (size_t i= 0; i < b.size(); ++i) g[i]= Z::raw((unsigned)b[i]);
 }

 void run() { d= poly_extgcd_x(f, g, x); }

 bool impossible() const { return d.size() != 1; }

 std::vector<i64> answer() const {
  if (d.size() != 1 || x.empty()) return {};
  const Z id0= d[0].inv();
  std::vector<i64> r(x.size());
  for (size_t i= 0; i < x.size(); ++i) r[i]= (x[i] * id0).val();
  return r;
 }
};
