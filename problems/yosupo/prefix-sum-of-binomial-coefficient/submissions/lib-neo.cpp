#include "pj.hpp"
// Σ_{i=0}^{K} C(N, i) mod 998244353 (T <= 200000、0 <= K <= N <= 200000)。
//
// neo の BinomialPrefixSum で、クエリを Mo と同じ並び (N を max_n / sqrt(T) ごとのブロックに切り、
// 同じブロックの中は K を昇順と降順の交互に) に並べて 1 つずつ渡す。状態 (N, K, 和) を 1 歩ずつ
// 動かすので、動く距離の合計が O((max_n + T) sqrt(max_n)) になる。
#include <algorithm>
#include <cmath>
#include <numeric>
#include "neo/algo/count/nt/binomial_prefix_sum.hpp"
#include "neo/base/core/algebra/ZMod.hpp"

using Z = ZMod<998244353>;

signed main() {
  int t;
  must_scan(scanf("%d", &t), 1);
  vector<int> ns(t), ks(t);
  int max_n = 0;
  for (int i = 0; i < t; ++i) must_scan(scanf("%d %d", &ns[i], &ks[i]), 2), max_n = max(max_n, ns[i]);
  if (t == 0) return 0;
  const int block = max(1, (int)(max_n / std::sqrt((double)t)));
  vector<int> ord(t);
  std::iota(ord.begin(), ord.end(), 0);
  std::sort(ord.begin(), ord.end(), [&](int a, int b) {
    const int x = ns[a] / block, y = ns[b] / block;
    if (x != y) return x < y;
    if (ks[a] != ks[b]) return (x & 1) ? ks[a] > ks[b] : ks[a] < ks[b];
    return a < b;
  });
  BinomialPrefixSum<Z> s(max_n);
  vector<u32> ans(t);
  for (int id : ord) ans[id] = s(ns[id], ks[id]).val();
  print_all(ans);
  return 0;
}
