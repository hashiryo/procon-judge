#pragma once
// NeoLibrary の Alien Trick (neo/algo/optimize/search/alien_trick.hpp)。罰金 λ つきの DP に
// (値, 選んだ個数) の組を持たせ、λ を二分する。個数をちょうど k に固定しないので、状態は前の 3 つだけでよい。
#include <algorithm>
#include "pj.hpp"
#include "neo/algo/optimize/search/alien_trick.hpp"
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
  long long mx= 0;
  for(auto x: a) mx= std::max(mx, x);
  // 罰金 λ つきの最小値と、そのときの個数。同点は個数の小さいほうを返す。
  auto solve= [&](long long lam) -> pair<long long, long long> {
   pair<long long, long long> d1{0, 0}, d2{0, 0}, d3{0, 0};  // dp[i-1], dp[i-2], dp[i-3]
   for(int i= 1; i <= n; ++i) {
    pair<long long, long long> cur= std::min(d1, pair<long long, long long>{d3.first + a[i - 1] + lam, d3.second + 1});
    d3= d2, d2= d1, d1= cur;
   }
   return d1;
  };
  ans= alien_trick(k, -(mx + 1) * (k + 1), 1, solve);
 }
 long long answer() const { return ans; }
};
