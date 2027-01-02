#pragma once
// tangent Graeffe の根の試作。8 レーンでの base のべき、零点の走査のベクトル化、x A' と B をまとめた評価。
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/ntt.hpp"
#include "_shared/poly/poly_roots_graeffe_v2.hpp"
inline vector<u32> run(const vector<u32>& f) {
 using Z= ZMod<998244353>;
 vector<Z> g(f.size());
 for(size_t i= 0; i < f.size(); ++i) g[i]= Z::raw(f[i]);
 const auto rs= poly_roots_v2(g);
 vector<u32> r(rs.size());
 for(size_t i= 0; i < rs.size(); ++i) r[i]= rs[i].val();
 return r;
}
