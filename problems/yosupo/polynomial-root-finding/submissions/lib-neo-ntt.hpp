#pragma once
// Cantor–Zassenhaus を NTT の核の上で回す (Barrett の余り、gcd は poly_divmod_fast)。既定の核で回す。
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/ntt.hpp"
#include "_shared/poly/poly_roots_fast.hpp"

inline vector<u32> run(const vector<u32>& f) {
 using Z= ZMod<998244353>;
 std::vector<Z> g(f.size());
 for (size_t i= 0; i < f.size(); ++i) g[i]= Z::raw(f[i]);
 const std::vector<Z> rs= poly_roots_fast(g);
 std::vector<u32> r(rs.size());
 for (size_t i= 0; i < rs.size(); ++i) r[i]= rs[i].val();
 return r;
}
