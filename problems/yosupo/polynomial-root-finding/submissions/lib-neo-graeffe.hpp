#pragma once
// poly_roots の tangent Graeffe 版 (実験版、_shared/poly/poly_roots_graeffe.hpp)。法 998244353。
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "_shared/poly/poly_roots_graeffe.hpp"

inline vector<u32> run(const vector<u32>& f) {
 using Z= ZMod<998244353>;
 std::vector<Z> g(f.size());
 for (size_t i= 0; i < f.size(); ++i) g[i]= Z::raw(f[i]);
 const std::vector<Z> rs= poly_roots(g);
 std::vector<u32> r(rs.size());
 for (size_t i= 0; i < rs.size(); ++i) r[i]= rs[i].val();
 return r;
}
