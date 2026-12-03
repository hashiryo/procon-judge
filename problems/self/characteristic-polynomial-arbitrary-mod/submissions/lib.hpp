#pragma once
// 今の Library の characteristic_polynomial(A, true)。合成数の法では互除法で要を作り、割り算を使わない。
#include "../common.hpp"
#include "mylib/algebra/ModInt_Runtime.hpp"
#include "mylib/algebra/characteristic_polynomial.hpp"
inline vector<u32> run(int n, u32 mod, const vector<vector<u32>>& M) {
 using Mint= ModInt_Runtime<int>;
 Mint::set_mod(mod);
 Matrix<Mint> A(n, n);
 for(int i= 0; i < n; ++i)
  for(int j= 0; j < n; ++j) A[i][j]= Mint(M[i][j]);
 auto p= characteristic_polynomial(A, true);
 vector<u32> res(n + 1);
 for(int i= 0; i <= n; ++i) res[i]= p[i].val();
 return res;
}
