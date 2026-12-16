#pragma once
// NeoLibrary の sparse_fps::pow (neo/base/core/poly/sparse_fps.hpp)。この問題で書き比べた sp1 を、法を定数にしない形で写したもの。
// lib-neo.hpp との違いは、入力を長さ n の密な vector にせず、(次数, 係数) の列をそのまま 0 でない項の列として渡すこと。
// 密な vector の確保と、そこから 0 でない項を拾い直す走査をしない。
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/poly/sparse_fps.hpp"
inline vector<u32> run(int n, u64 m, const vector<pair<int, u32>>& f) {
 using Z= ZMod<998244353>;
 vector<pair<int, Z>> a;
 a.reserve(f.size());
 for(auto [i, v]: f) a.emplace_back(i, Z::raw(v));
 const vector<Z> g= sparse_fps::pow(a, (long long)m, n);
 vector<u32> r(g.size());
 for(size_t i= 0; i < g.size(); ++i) r[i]= g[i].val();
 return r;
}
