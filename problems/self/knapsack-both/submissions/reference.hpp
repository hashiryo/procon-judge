#pragma once
// 参照実装 (ライブラリを読まない)。重さで回す DP。重さ 0 の品物は後ろから回すので 1 回だけ選ばれる。
#include <algorithm>
#include <vector>
inline long long run(const std::vector<long long> &v, const std::vector<long long> &w, long long cap) {
  const int c = int(cap);
  std::vector<long long> dp(c + 1, 0);
  for (size_t i = 0; i < v.size(); ++i) {
    const int wi = int(w[i]);
    for (int j = c; j >= wi; --j) {
      const long long cand = dp[j - wi] + v[i];
      if (cand > dp[j]) dp[j] = cand;
    }
  }
  return dp[c];
}
