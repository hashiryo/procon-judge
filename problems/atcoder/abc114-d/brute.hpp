#pragma once
#include <utility>
#include <vector>

// pj testdata crosscheck の愚直解。N! を 128 bit で作り、試し割りで素因数分解してから、
// 指数 a_i を 0 から e_i まで動かす選び方を全部列挙し、約数の個数 Π(a_i + 1) が 75 になる
// 組み合わせを数える。小さい種 (seed 1000 以上、N <= 20) だけで使う。
namespace atcoder_abc114_d_brute {
inline int dfs(const std::vector<std::pair<unsigned long long, int>>& f, std::size_t i, long long divs) {
  if (i == f.size()) return divs == 75 ? 1 : 0;
  int cnt = 0;
  for (int a = 0; a <= f[i].second; ++a) cnt += dfs(f, i + 1, divs * (a + 1));
  return cnt;
}
}  // namespace atcoder_abc114_d_brute

inline long long run(int n) {
  using namespace atcoder_abc114_d_brute;
  using u128 = unsigned __int128;
  u128 v = 1;
  for (int i = 2; i <= n; ++i) v *= i;
  unsigned long long x = (unsigned long long)v;
  std::vector<std::pair<unsigned long long, int>> f;
  for (unsigned long long p = 2; p * p <= x; ++p) {
    if (x % p) continue;
    int e = 0;
    for (; x % p == 0; x /= p) ++e;
    f.emplace_back(p, e);
  }
  if (x > 1) f.emplace_back(x, 1);
  return dfs(f, 0, 1);
}
