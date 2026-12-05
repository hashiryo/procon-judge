#pragma once
// 手書きの WQS 二分探索。罰金 λ つきの DP に (値, 選んだ個数) の組を持たせ、個数が k をまたぐ λ を
// 二分する。終わりに両端の λ で h(λ) - λ k を作り、大きいほうを答える。ライブラリを使わない。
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
  long long mx= 0;
  for(auto x: a) mx= std::max(mx, x);
  auto solve= [&](long long lam) -> pair<long long, long long> {
   pair<long long, long long> d1{0, 0}, d2{0, 0}, d3{0, 0};
   for(int i= 1; i <= n; ++i) {
    pair<long long, long long> cur= std::min(d1, pair<long long, long long>{d3.first + a[i - 1] + lam, d3.second + 1});
    d3= d2, d2= d1, d1= cur;
   }
   return d1;
  };
  long long lo= -(mx + 1) * (k + 1), hi= 1;
  auto [vlo, klo]= solve(lo);
  auto [vhi, khi]= solve(hi);
  while(hi - lo > 1) {
   const long long mid= lo + (hi - lo) / 2;
   auto [v, cnt]= solve(mid);
   if(cnt >= k) lo= mid, vlo= v;
   else hi= mid, vhi= v;
  }
  const long long x= vlo - lo * k, y= vhi - hi * k;
  ans= std::max(x, y);
 }
 long long answer() const { return ans; }
};
