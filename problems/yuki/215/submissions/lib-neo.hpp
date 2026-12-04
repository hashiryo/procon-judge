#pragma once
// NeoLibrary の畳み込み (Crt) と div_at (neo/algo/compute/poly/linear_recurrence.hpp) で
// ゴールする方法の数を出す。今の Library の lib-dp-convolve.hpp と同じ算法:
// 素数側と合成数側の出目の分布を配列の DP で別々に作り、1 回の畳み込みで合わせてから
// 有理関数の第 N 項を Bostan-Mori で出す。法 1e9+7 は NTT に使える素数ではないので Crt を使う。
#include <vector>
#include "pj.hpp"
#include "neo/algo/compute/poly/linear_recurrence.hpp"
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/convolve.hpp"
#include "neo/base/core/convolve/crt.hpp"
#include "neo/base/core/convolve/ntt.hpp"

struct Solver {
 i64 n;
 int p, c;
 i64 ans= 0;

 Solver(i64 n, int p, int c): n(n), p(p), c(c) {}

 void run() {
  using Mint= ZMod<1000000007>;
  const int max_p= 13 * p + 1, max_c= 12 * c + 1;
  vector<vector<Mint>> dp1(p + 1, vector<Mint>(max_p)), dp2(c + 1, vector<Mint>(max_c));
  dp1[0][0]= 1;
  dp2[0][0]= 1;
  for(int v: {2, 3, 5, 7, 11, 13})
   for(int i= 0; i < p; i++)
    for(int j= 0; j + v < max_p; j++) dp1[i + 1][j + v]+= dp1[i][j];
  for(int v: {4, 6, 8, 9, 10, 12})
   for(int i= 0; i < c; i++)
    for(int j= 0; j + v < max_c; j++) dp2[i + 1][j + v]+= dp2[i][j];
  auto f= convolve(dp1[p], dp2[c]), g= f;
  const int d= (int)f.size();
  for(int i= 0; i < d; i++) f[0]-= f[i];
  for(int i= 1; i < d; i++) f[i]+= f[i - 1];
  g[0]-= 1;
  ans= div_at<Mint>(f, g, n - 1).val();
 }

 i64 answer() const { return ans; }
};
