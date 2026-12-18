#pragma once
// 素直な Ryser (Gray 符号の順)。行の和 r[k] を 1 列ずつ足し引きし、n 個の積を取る。
// 部分集合 S の符号は (-1)^{|S|} で、全体に (-1)^n を掛ける。作業領域は O(n)。
int solve(int n, const vector<vector<int>> &a) {
  static constexpr unsigned P = 998244353;
  if (n == 0) return 1;
  unsigned r[32] = {};
  unsigned total = 0;
  const unsigned N = 1u << n;
  for (unsigned i = 1; i < N; ++i) {
    const unsigned g = i ^ (i >> 1);
    const int j = __builtin_ctz(i);
    if (g >> j & 1) {
      for (int k = 0; k < n; ++k) {
        const unsigned x = a[k][j];
        r[k] += x;
        if (r[k] >= P) r[k] -= P;
      }
    } else {
      for (int k = 0; k < n; ++k) {
        const unsigned x = a[k][j];
        r[k] = r[k] >= x ? r[k] - x : r[k] + P - x;
      }
    }
    unsigned long long prod = 1;
    for (int k = 0; k < n; ++k) prod = prod * r[k] % P;
    const unsigned v = (unsigned)prod;
    if (__builtin_parity(g)) total = total >= v ? total - v : total + P - v;
    else {
      total += v;
      if (total >= P) total -= P;
    }
  }
  if (n & 1) total = total ? P - total : 0;
  return (int)total;
}
