#pragma once
// 愚直解 (pj testdata crosscheck 用)。列 0, ..., n - 1 の順列をすべて試し、積の和を
// mod 998244353 で取る。n <= 8 の小さい入力だけを想定する。
#include <algorithm>
#include <numeric>
#include <vector>

inline int solve(int n, const std::vector<std::vector<int>> &a) {
  static constexpr unsigned long long P = 998244353;
  if (n == 0) return 1;
  std::vector<int> p(n);
  std::iota(p.begin(), p.end(), 0);
  unsigned long long total = 0;
  do {
    unsigned long long term = 1;
    for (int i = 0; i < n; ++i) term = term * (unsigned)a[i][p[i]] % P;
    total += term;
    if (total >= P) total -= P;
  } while (std::next_permutation(p.begin(), p.end()));
  return (int)total;
}
