#pragma once
// 手書きの Dinkelbach。比を (num, den) の分数で持ち、max (den (和 v) - num (和 c)) を den v - num c の
// 大きい順に k 個とって返す。返ってきた比が今の比と同じになったら止まり、比を出す。ライブラリを使わない。
#include <algorithm>
#include <numeric>
#include "pj.hpp"
struct Solver {
 int n, k;
 vector<pair<long long, long long>> vc;
 long double ans = 0;
 explicit Solver(int n, int k, const vector<pair<long long, long long>>& vc): n(n), k(k), vc(vc) {}
 void run() {
  vector<pair<__int128, int>> key(n);
  auto solve= [&](long long num, long long den) {
   for(int i= 0; i < n; ++i) key[i]= {(__int128)den * vc[i].first - (__int128)num * vc[i].second, i};
   std::nth_element(key.begin(), key.begin() + (k - 1), key.end(), [](const auto& x, const auto& y) { return x.first > y.first; });
   long long p= 0, q= 0;
   for(int i= 0; i < k; ++i) p+= vc[key[i].second].first, q+= vc[key[i].second].second;
   return pair<long long, long long>{p, q};
  };
  long long num= 0, den= 1;
  for(int it= 0; it < 60; ++it) {
   const auto [p, q]= solve(num, den);
   if((__int128)p * den == (__int128)num * q) break;
   num= p, den= q;
  }
  ans= (long double)num / (long double)den;
 }
 long double answer() const { return ans; }
};
