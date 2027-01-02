#pragma once
// NeoLibrary の fps::inv (neo/base/core/poly/fps.hpp) を密な列で呼ぶ。sparse_fps::inv と比べる。
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/poly/fps.hpp"
#include "neo/base/core/convolve/ntt.hpp"
inline auto run(int n, const vector<pair<int, u32>>& f) {
 using Z= ZMod<998244353>;
 vector<Z> a(n);
 for(auto [i, v]: f) a[i]= Z::raw(v);
 return fps::inv(a, n);
}
