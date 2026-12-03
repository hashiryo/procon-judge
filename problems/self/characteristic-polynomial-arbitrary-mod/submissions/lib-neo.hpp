#pragma once
// NeoLibrary の characteristic_polynomial (neo/algo/compute/linalg/characteristic_polynomial.hpp) を ZMod<0> で。
// 法が素数なら核の速い道、合成数なら hessenberg の互除法の道で求まる。
#include "../common.hpp"
#include "neo/algo/compute/linalg/characteristic_polynomial.hpp"
inline vector<u32> run(int n, u32 mod, const vector<vector<u32>>& M) {
 using Z= ZMod<0>;
 Z::set_mod(mod);
 Matrix<Z> A(n, n);
 for(int i= 0; i < n; ++i)
  for(int j= 0; j < n; ++j) A[i][j]= Z::raw(M[i][j]);
 const auto p= characteristic_polynomial(std::move(A));
 vector<u32> res(n + 1);
 for(int i= 0; i <= n; ++i) res[i]= p[i].val();
 return res;
}
