#pragma once
// NeoLibrary の XorBasis と、U の値の並びを直接受ける intersection (neo/base/core/linalg/XorBasis.hpp)。
// 元の多いほうを a にして、少ないほうの元の並びをそのまま intersection に渡す (少ないほうの基底を作らない)。
// 問題の入力は 30 bit で線形独立なので、30 本のときと空のときは共通部分がすぐ決まる。
#include "../common.hpp"
#include "neo/base/core/linalg/XorBasis.hpp"
inline int run(const u32* u, int n, const u32* v, int m, u32* w) {
 if(n < m) swap(u, v), swap(n, m);
 if(m == 0) return 0;
 if(n == 30) {
  for(int i= 0; i < m; ++i) w[i]= v[i];
  return m;
 }
 XorBasis<u32> a;
 for(int i= 0; i < n; ++i) a.insert(u[i]);
 const XorBasis<u32> c= intersection(a, std::span<const u32>(v, m));
 for(int i= 0; i < c.size(); ++i) w[i]= c[i];
 return c.size();
}
