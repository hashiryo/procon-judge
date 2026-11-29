// NeoLibrary の max_weight_matching (neo/algo/optimize/matching/weighted_matching.hpp) で解く。行列の成分をそのまま辺に
// して渡す (多重辺は重い方を使い、自己ループは使わない)。
#include <array>
#include <iostream>
#include <vector>
#include "neo/algo/optimize/matching/weighted_matching.hpp"
using namespace std;
signed main() {
 cin.tie(0);
 ios::sync_with_stdio(0);
 int n;
 cin >> n;
 vector<array<int, 2>> es;
 vector<long long> w;
 es.reserve(n * n), w.reserve(n * n);
 for(int i= 0; i < n; ++i)
  for(int j= 0; j < n; ++j) {
   long long F;
   cin >> F;
   es.push_back({i, j}), w.push_back(F);
  }
 cout << max_weight_matching(n, es, w).weight << '\n';
 return 0;
}
