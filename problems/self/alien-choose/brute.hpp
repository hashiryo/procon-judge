#pragma once
// 愚直解。選ぶ個数を DP の状態に持つ O(NK) の DP。突き合わせ専用で、提出ではない。
#include <algorithm>
#include "pj.hpp"
struct Solver {
 int n, k;
 vector<long long> a;
 long long ans = 0;
 explicit Solver(int n, int k, const vector<long long>& a): n(n), k(k), a(a) {}
 void run() {
  if(k > (n + 2) / 3) {
   ans= -1;
   return;
  }
  const long long INF= 4000000000000000000LL;
  vector<vector<long long>> dp(k + 1, vector<long long>(n + 1, INF));
  for(int i= 0; i <= n; ++i) dp[0][i]= 0;
  for(int j= 1; j <= k; ++j)
   for(int i= 1; i <= n; ++i) dp[j][i]= std::min(dp[j][i - 1], dp[j - 1][std::max(0, i - 3)] + a[i - 1]);
  ans= dp[k][n];
 }
 long long answer() const { return ans; }
};
