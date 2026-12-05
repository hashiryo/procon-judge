#pragma once
// 罰金 λ を 1 個あたりに足して個数を自由にした最小値を、λ について Fibonacci 探索で最大化する
// (Alien Trick の、個数を返さない形)。f(k) = ちょうど k 個の最小値は下に凸なので、
// g(λ) = min_j (f(j) + λ j) - λ k は λ について上に凸になり、その最大が f(k)。
// O(N log(N maxA))。全体二分を使わない解き方で、期待出力もこの提出が作る。
#include <algorithm>
#include "pj.hpp"
struct Solver {
 int n, k;
 vector<long long> a;
 long long ans = 0;
 explicit Solver(int n, int k, const vector<long long>& a): n(n), k(k), a(a) {}
 // [l, r] の整数で単峰 (上に凸) な g の最大を Fibonacci 探索で返す。
 template <class G> static long long fib_max(long long l, long long r, const G& g) {
  long long s= 1, t= 2, p= l - 1, x, q, y;
  for(long long e= r - l + 2; t < e;) std::swap(s+= t, t);
  q= p + t, x= q - s;
  long long fx= g(x), fy;
  for(bool lm; p + q != 2 * x;) {
   if(y= p + q - x; r < y) q= p, p= y;
   else {
    fy= g(y);
    if(lm= fx > fy; lm) q= p, p= y;
    else p= x, x= y, fx= fy;
   }
  }
  return fx;
 }
 void run() {
  if(k > (n + 2) / 3) {
   ans= -1;
   return;
  }
  long long mx= 0;
  for(auto x: a) mx= std::max(mx, x);
  // 罰金 λ つきの最小値。dp[i] = min(dp[i-1], dp[i-3] + a[i-1] + λ)。
  auto pen= [&](long long lam) -> long long {
   long long d1= 0, d2= 0, d3= 0;  // dp[i-1], dp[i-2], dp[i-3]
   for(int i= 1; i <= n; ++i) {
    const long long cur= std::min(d1, d3 + a[i - 1] + lam);
    d3= d2, d2= d1, d1= cur;
   }
   return d1;
  };
  auto g= [&](long long lam) { return pen(lam) - lam * k; };
  ans= fib_max(-(mx + 1) * (k + 1), 0, g);
 }
 long long answer() const { return ans; }
};
