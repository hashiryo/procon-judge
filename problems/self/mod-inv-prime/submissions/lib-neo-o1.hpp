#pragma once
#include "../common.hpp"
// NeoLibrary の FareyInverse を使う。法 p を固定して Farey の表と逆元の表を作り (maspy の 1 問 O(1) の方法)、
// a^{-1} = den · num^{-1} を区画 1 回で引く。前計算は run の中 (計測区間) で行う。
// neo/base/core/nt/farey_mod.hpp が変わると測り直される。
#include "neo/base/core/nt/farey_mod.hpp"
inline vector<u32> run(u32 p, const vector<u32>& qs) {
 FareyInverse fi(p);
 vector<u32> ans;
 ans.reserve(qs.size());
 for(u32 a : qs) ans.push_back(a % p == 0 ? u32(-1) : fi.inv(a));
 return ans;
}
