#pragma once
// poly_factorize の試作。余りを rev(f)^{-1} の Barrett の形にし、Frobenius の行列の掛け算を AVX2 の足し掛けにする (実行時の法のまま)。
#include "neo/base/core/algebra/ZMod.hpp"
#include "_shared/poly/poly_factorize_fast.hpp"
inline vector<pair<int, vector<u32>>> run(u32 p, const vector<u32>& a) {
 using Z= ZMod<0>;
 Z::set_mod(p);
 vector<Z> f(a.size());
 for(size_t i= 0; i < a.size(); ++i) f[i]= Z(a[i]);
 vector<pair<int, vector<u32>>> res;
 for(auto& [g, e]: poly_factorize_fast(f)) {
  vector<u32> b(g.size());
  for(size_t i= 0; i < g.size(); ++i) b[i]= g[i].val();
  res.push_back({e, b});
 }
 return res;
}
