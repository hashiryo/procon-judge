#pragma once
// 前から知られている O(S sqrt(S) / 64) の方法。同じ値の k 個を 1, 2, 4, ..., 残り の束に分けて束の数を減らし、作れる数の bit の列を束ごとにずらして足す。
// 選び方を戻せるように、束ごとに、新しく立った bit に束の番号を付ける。
#include <algorithm>
#include <cstdint>
#include <numeric>
#include <vector>
inline std::vector<std::vector<int>> solve(const std::vector<int>& a, const std::vector<int>& xs) {
  using u64 = std::uint64_t;
  const int n = int(a.size()), total = std::accumulate(a.begin(), a.end(), 0);
  std::vector<int> order(n);
  std::iota(order.begin(), order.end(), 0), std::sort(order.begin(), order.end(), [&](int i, int j) { return a[i] < a[j]; });
  struct Bundle {
    int from, count;  // order[from, from + count) の束
  };
  std::vector<Bundle> bundles;
  for (int l = 0, r = 0; l < n; l = r) {
    while (r < n && a[order[r]] == a[order[l]]) ++r;
    for (int k = 1, at = l; at < r; k *= 2) bundles.push_back({at, std::min(k, r - at)}), at += bundles.back().count;
  }
  std::vector<int> first(total + 1);
  std::vector<u64> b(total / 64 + 1);
  b[0] = 1;
  int m = 0;
  for (int i = 0; i < int(bundles.size()); ++i) {
    const int v = a[order[bundles[i].from]] * bundles[i].count, q = v / 64, s = v % 64;
    m += v;
    for (int k = m / 64; k >= q; --k) {
      u64 t = b[k - q] << s;
      if (s && k > q) t |= b[k - q - 1] >> (64 - s);
      t &= ~b[k], b[k] |= t;
      for (; t; t &= t - 1) first[64 * k + __builtin_ctzll(t)] = i;
    }
  }
  std::vector<std::vector<int>> r;
  for (int x : xs) {
    std::vector<int> p;
    if (!(b[x / 64] >> (x % 64) & 1)) p.push_back(-1);
    else
      while (x) {
        const auto [from, count] = bundles[first[x]];
        p.insert(p.end(), order.begin() + from, order.begin() + from + count), x -= a[order[from]] * count;
      }
    r.push_back(p);
  }
  return r;
}
