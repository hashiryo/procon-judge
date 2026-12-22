#pragma once
// NeoLibrary の poly_inv_mod (half-gcd、neo/base/core/poly/poly_extgcd.hpp) を、既定の核で回す。
#include <optional>
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/ntt.hpp"
#include "neo/base/core/poly/poly_extgcd.hpp"

struct Solver {
 using Z= ZMod<998244353>;
 std::vector<Z> f, g;
 std::optional<std::vector<Z>> h;

 Solver(const std::vector<i64>& a, const std::vector<i64>& b): f(a.size()), g(b.size()) {
  for (size_t i= 0; i < a.size(); ++i) f[i]= Z::raw((unsigned)a[i]);
  for (size_t i= 0; i < b.size(); ++i) g[i]= Z::raw((unsigned)b[i]);
 }

 void run() { h= poly_inv_mod(f, g); }

 bool impossible() const { return !h; }

 std::vector<i64> answer() const {
  std::vector<i64> r(h->size());
  for (size_t i= 0; i < r.size(); ++i) r[i]= (*h)[i].val();
  return r;
 }
};
