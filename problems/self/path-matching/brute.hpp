#pragma once
// 愚直解。部分配列の個数を DP の状態に持つ O(nk) の DP。突き合わせ専用で、提出ではない。
#include <algorithm>
#include <vector>
#include "pj.hpp"
struct Solver {
 int n, k;
 vector<long long> a;
 long long ans = 0;
 explicit Solver(int n, int k, const vector<long long>& a): n(n), k(k), a(a) {}
 void run() {
  const long long NEG = -(1LL << 60);
  vector<long long> p(n + 1, 0);
  for (int i = 0; i < n; ++i) p[i + 1] = p[i] + a[i];
  // prev[i]: 先頭 i 要素から j - 1 個の部分配列を選ぶ最大。cur[i]: j 個のとき。
  // cur[i] = max(cur[i - 1], p[i] + max_{l < i} (prev[l] - p[l]))。
  vector<long long> prev(n + 1, 0), cur(n + 1, NEG);
  for (int j = 1; j <= k; ++j) {
   std::fill(cur.begin(), cur.end(), NEG);
   long long best = NEG;
   for (int i = 1; i <= n; ++i) {
    best = std::max(best, prev[i - 1] - p[i - 1]);
    cur[i] = std::max(cur[i - 1], p[i] + best);
   }
   prev.swap(cur);
  }
  ans = prev[n];
 }
 long long answer() const { return ans; }
};
