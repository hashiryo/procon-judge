#pragma once
// NeoLibrary の Alien Trick で、内側の DP の (罰金込みの値, 個数) を 1 語に詰める形。
// 値が 4.4e18 まで行くので 128 bit に詰める (値 × (n + 1) + 個数)。組で持つより比較が軽い。
// 値の幅 × (n + 1) が 128 bit に収まる範囲で使える。
#include <algorithm>
#include "pj.hpp"
#include "neo/algo/optimize/search/alien_trick.hpp"
struct Solver {
 int n, k;
 vector<long long> a;
 long long ans = 0;
 __int128 w;
 explicit Solver(int n, int k, const vector<long long>& a): n(n), k(k), a(a), w((__int128)n + 1) {}
 void run() {
  if(k > (n + 2) / 3) {
   ans= -1;
   return;
  }
  long long mx= 0;
  for(auto x: a) mx= std::max(mx, x);
  auto solve= [&](long long lam) -> pair<long long, long long> {
   __int128 d1= 0, d2= 0, d3= 0;  // dp[i-1], dp[i-2], dp[i-3]
   for(int i= 1; i <= n; ++i) {
    const __int128 take= d3 + (__int128)(a[i - 1] + lam) * w + 1;
    const __int128 cur= d1 < take ? d1 : take;
    d3= d2, d2= d1, d1= cur;
   }
   const long long cnt= (long long)(((d1 % w) + w) % w);
   return {(long long)((d1 - cnt) / w), cnt};
  };
  ans= alien_trick(k, -(mx + 1) * (k + 1), 1, solve);
 }
 long long answer() const { return ans; }
};
