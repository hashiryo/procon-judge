#pragma once
// 比 t を 2^40 分の 1 刻みの整数 T で表し、「2^40 (和 v) - T (和 c) >= 0 となる k 個の選び方があるか」を
// exact に判定して二分する。T / 2^40 <= t* を満たす最大の T が求まるので、誤差は 2^-40 以下。
// Dinkelbach を使わない別の解き方で、期待出力もこの提出が作る。O(n log(maxv / minc * 2^40))。
#include <algorithm>
#include "pj.hpp"
struct Solver {
 int n, k;
 vector<pair<long long, long long>> vc;
 long double ans = 0;
 explicit Solver(int n, int k, const vector<pair<long long, long long>>& vc): n(n), k(k), vc(vc) {}
 void run() {
  long long maxv= 0, minc= 1000000000000000000LL;
  for(auto& [v, c]: vc) maxv= std::max(maxv, v), minc= std::min(minc, c);
  // どの選び方の比も maxv / minc 以下なので、T はこの上まで見れば足りる。
  const __int128 sc= (__int128)1 << 40;
  __int128 lo= 0, hi= ((__int128)maxv * sc) / minc + 2;
  vector<pair<__int128, int>> key(n);
  while(hi - lo > 1) {
   const __int128 mid= (lo + hi) / 2;
   for(int i= 0; i < n; ++i) key[i]= {sc * vc[i].first - mid * vc[i].second, i};
   std::nth_element(key.begin(), key.begin() + (k - 1), key.end(), [](const auto& x, const auto& y) { return x.first > y.first; });
   __int128 sum= 0;
   for(int i= 0; i < k; ++i) sum+= key[i].first;
   if(sum >= 0) lo= mid;
   else hi= mid;
  }
  ans= (long double)lo / (long double)sc;
 }
 long double answer() const { return ans; }
};
