#pragma once
// 愚直解。ちょうど k 個の選び方を全部試し、(和 v) / (和 c) の最大を exact に比べる。突き合わせ専用で、
// 提出ではない。n <= 14 でだけ使う。
#include <algorithm>
#include "pj.hpp"
struct Solver {
 int n, k;
 vector<pair<long long, long long>> vc;
 long double ans = 0;
 explicit Solver(int n, int k, const vector<pair<long long, long long>>& vc): n(n), k(k), vc(vc) {}
 void run() {
  long long bp= 0, bq= 1;
  bool first= true;
  for(int mask= 0; mask < (1 << n); ++mask) {
   if(__builtin_popcount((unsigned)mask) != k) continue;
   long long p= 0, q= 0;
   for(int i= 0; i < n; ++i)
    if(mask >> i & 1) p+= vc[i].first, q+= vc[i].second;
   if(first || (__int128)p * bq > (__int128)bp * q) bp= p, bq= q, first= false;
  }
  ans= (long double)bp / (long double)bq;
 }
 long double answer() const { return ans; }
};
