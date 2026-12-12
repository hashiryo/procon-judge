#pragma once

// pj testdata crosscheck の愚直解。N 個の位置に、その時点の残りの積 R の約数を順に選ぶ全探索。
// 最後の位置まで選んで R = 1 なら 1 通りと数える。小さい種 (seed 1000 以上、N <= 5、M <= 120)
// だけで使う。約数の個数は高々 16 個なので、全探索でもすぐ終わる。
namespace atcoder_abc110_d_brute {
inline long long dfs(int i, int n, unsigned long long r) {
  if (i == n) return r == 1 ? 1 : 0;
  long long ret = 0;
  for (unsigned long long d = 1; d <= r; ++d)
    if (r % d == 0) ret += dfs(i + 1, n, r / d);
  return ret;
}
}  // namespace atcoder_abc110_d_brute

inline long long run(int n, long long m) {
  return atcoder_abc110_d_brute::dfs(0, n, (unsigned long long)m);
}
