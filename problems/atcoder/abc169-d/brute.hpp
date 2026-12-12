#pragma once
#include <algorithm>
#include <cstddef>
#include <unordered_map>
#include <vector>

// pj testdata crosscheck の愚直解。素因数分解は試し割りで行い、素数ごとに、
// 「残りの指数 rem から、まだ使っていない指数 a を選んで引く」全探索で操作の最大回数を出す。
// 状態 (rem, 使った指数の集合) は同じ答えなので覚えておく。小さい種 (seed 1000 以上、
// N <= 10^5) だけで使う。
namespace atcoder_abc169_d_brute {
// キーは (rem << 40) | mask。rem は 60 未満、mask は指数 1 から 40 まで。
inline int dfs(int rem, unsigned long long mask, std::unordered_map<unsigned long long, int>& memo) {
  const unsigned long long key = ((unsigned long long)rem << 40) | mask;
  const auto it = memo.find(key);
  if (it != memo.end()) return it->second;
  int best = 0;
  for (int a = 1; a <= rem; ++a)
    if (!((mask >> (a - 1)) & 1))
      best = std::max(best, 1 + dfs(rem - a, mask | (1ull << (a - 1)), memo));
  return memo[key] = best;
}
}  // namespace atcoder_abc169_d_brute

inline long long run(unsigned long long n) {
  using namespace atcoder_abc169_d_brute;
  long long ans = 0;
  for (unsigned long long p = 2; p * p <= n; ++p) {
    if (n % p) continue;
    int e = 0;
    for (; n % p == 0; n /= p) ++e;
    std::unordered_map<unsigned long long, int> memo;
    ans += dfs(e, 0, memo);
  }
  if (n > 1) ans += 1;  // 指数 1 の素数
  return ans;
}
