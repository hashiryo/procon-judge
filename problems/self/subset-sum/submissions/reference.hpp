#pragma once
// Um_nik の記事 (https://codeforces.com/blog/entry/160077) の O(S) の方法を、記事の書き方のまま使う。
// first[x] は、x を作れるようになったのが何番目の数を足したときか。D_i (i 番目で増えた数) を、1 つ前の数 a_{i-1} を間隔とする等差数列に分け、先頭の候補を D_{i-1} から作る。
#include <algorithm>
#include <numeric>
#include <utility>
#include <vector>
inline std::vector<std::vector<int>> solve(const std::vector<int>& a, const std::vector<int>& xs) {
  const int n = int(a.size()), total = std::accumulate(a.begin(), a.end(), 0), NEVER = n + 1;
  std::vector<int> first(total + 1, NEVER), old{a[0]}, now;
  first[0] = 0, first[a[0]] = 1;
  int m = a[0];
  for (int i = 2; i <= n; ++i) {
    const int v = a[i - 1], u = a[i - 2];
    now.clear();
    for (int p : old)
      for (int x : {p + u, m + v - p})
        for (; x >= v && x <= m + v && first[x] == NEVER && first[x - v] < i; x += u) now.push_back(x), first[x] = i;
    std::swap(old, now), m += v;
  }
  std::vector<std::vector<int>> r;
  for (int x : xs) {
    std::vector<int> p;
    if (first[x] == NEVER) p.push_back(-1);
    else
      for (; x; x -= a[first[x] - 1]) p.push_back(first[x] - 1);
    r.push_back(p);
  }
  return r;
}
