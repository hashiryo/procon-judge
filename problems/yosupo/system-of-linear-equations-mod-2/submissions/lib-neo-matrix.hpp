#pragma once
// NeoLibrary の Matrix<ZMod<2>> (neo/base/core/linalg/BitMatrix.hpp の bit の実装) と自由関数 solve_with_kernel。
// 中は BitMatrix の solve_with_kernel で、核の基底は行に並ぶ。
#include "../common.hpp"
#include "neo/base/core/linalg/BitMatrix.hpp"
inline vector<string> run(int, int m, const vector<string>& a, const vector<int>& b) {
 vector<ZMod<2>> bv(b.size());
 for(int i= 0; i < (int)b.size(); ++i) bv[i]= ZMod<2>(b[i]);
 auto r= solve_with_kernel(Matrix<ZMod<2>>(a), bv);
 if(!r) return {};
 const auto& [x, k]= *r;
 vector<string> res;
 res.reserve(k.height() + 1);
 string& s= res.emplace_back(m, '0');
 for(int j= 0; j < m; ++j) s[j]+= x[j].val() & 1;
 for(auto& t: k.to_strings()) res.push_back(std::move(t));
 return res;
}
