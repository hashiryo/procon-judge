#pragma once
#include <vector>

// pj testdata crosscheck の愚直解。パスカルの三角形で C(n, k) を全部作り、
// 2^n - 1 - C(n, a) - C(n, b) をそのまま整数で出す。小さい種 (seed 1000 以上、
// 2 <= n <= 20) だけで使う。
inline long long run(long long n, long long a, long long b) {
  std::vector<std::vector<unsigned long long>> c((std::size_t)n + 1);
  for (auto& row : c) row.assign((std::size_t)n + 1, 0);
  c[0][0] = 1;
  for (long long i = 1; i <= n; ++i) {
    c[(std::size_t)i][0] = 1;
    for (long long j = 1; j <= i; ++j) c[(std::size_t)i][(std::size_t)j] = c[(std::size_t)(i - 1)][(std::size_t)(j - 1)] + c[(std::size_t)(i - 1)][(std::size_t)j];
  }
  const unsigned long long total = 1ull << n;
  return (long long)(total - 1 - c[(std::size_t)n][(std::size_t)a] - c[(std::size_t)n][(std::size_t)b]);
}
