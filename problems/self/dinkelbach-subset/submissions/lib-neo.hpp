#pragma once
// NeoLibrary の Dinkelbach (neo/algo/optimize/search/dinkelbach.hpp)。比 t = num / den を固定したときの
// max (den * (和 v) - num * (和 c)) を、den v - num c の大きい順に k 個とって返す。
#include <algorithm>
#include <tuple>
#include "pj.hpp"
#include "neo/algo/optimize/search/dinkelbach.hpp"
struct Solver {
 int n, k;
 vector<pair<long long, long long>> vc;
 long double ans = 0;
 long long num = 0, den = 1;  // 最適な比の既約分数
 explicit Solver(int n, int k, const vector<pair<long long, long long>>& vc): n(n), k(k), vc(vc) {}
 void run() {
  vector<pair<__int128, int>> key(n);
  auto solve= [&](long long num, long long den) {
   for(int i= 0; i < n; ++i) key[i]= {(__int128)den * vc[i].first - (__int128)num * vc[i].second, i};
   std::nth_element(key.begin(), key.begin() + (k - 1), key.end(), [](const auto& x, const auto& y) { return x.first > y.first; });
   __int128 val= 0;
   long long p= 0, q= 0;
   for(int i= 0; i < k; ++i) val+= key[i].first, p+= vc[key[i].second].first, q+= vc[key[i].second].second;
   return std::tuple<__int128, long long, long long>{val, p, q};
  };
  auto [p, q]= dinkelbach(solve);
  num= p, den= q;
  ans= (long double)num / (long double)den;
 }
 long double answer() const { return ans; }
};
