#pragma once
// NeoLibrary の fps::pow (neo/base/core/poly/fps.hpp) を密な列で呼ぶ。疎な口の sparse_fps::pow と比べる。
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/poly/fps.hpp"
#include "neo/base/core/convolve/ntt.hpp"
inline vector<u32> run(int n, u64 m, const vector<pair<int, u32>>& f) {
 using Z= ZMod<998244353>;
 vector<Z> a(n);
 for(auto [i, v]: f) a[i]= Z::raw(v);
 const vector<Z> g= fps::pow(a, (unsigned long long)m, n);
 vector<u32> r(g.size());
 for(size_t i= 0; i < g.size(); ++i) r[i]= g[i].val();
 return r;
}
