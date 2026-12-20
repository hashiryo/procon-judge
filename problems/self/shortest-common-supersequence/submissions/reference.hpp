#pragma once
// 期待出力を作る参照実装 (ライブラリを読まない)。素直な下から前向きの DP。
// 状態は (p_0, ..., p_{k-1}) (各文字列の先頭をどこまで覆ったか) で、添字の積で 1 次元に詰める。
// dp[状態] を「その状態に来るまでに使った最短の長さ」とし、添字の小さいほうから埋める。
// 状態の桁は割り算で出し、遷移は終わっていない文字列 i の次に必要な文字 c = s_i[p_i] を
// 足すものだけを見る (c と同じ文字を次に必要とする文字列がすべて 1 文字進む)。
// 空の文字列は無視する。状態の数は ∏(|s_i| + 1)。
#include <climits>
#include <cstddef>
#include <string>
#include <vector>

inline int solve(const std::vector<std::string> &ss) {
  std::vector<const std::string *> v;
  for (const auto &s : ss)
    if (!s.empty()) v.push_back(&s);
  const int k = (int)v.size();
  if (k == 0) return 0;
  std::vector<int> len(k), rad(k);
  std::vector<std::size_t> stride(k);
  std::size_t n = 1;
  for (int i = 0; i < k; ++i) {
    len[i] = (int)v[i]->size();
    rad[i] = len[i] + 1;
    stride[i] = n;
    n *= (std::size_t)rad[i];
  }
  std::vector<int> dp(n, INT_MAX);
  dp[0] = 0;
  std::vector<int> pos(k);
  for (std::size_t idx = 0; idx < n; ++idx) {
    const int cur = dp[idx];
    for (int i = 0; i < k; ++i) pos[i] = (int)((idx / stride[i]) % rad[i]);
    if (cur == INT_MAX) continue;
    for (int i = 0; i < k; ++i) {
      if (pos[i] == len[i]) continue;
      const char c = (*v[i])[pos[i]];
      std::size_t nxt = idx;
      for (int j = 0; j < k; ++j)
        if (pos[j] < len[j] && (*v[j])[pos[j]] == c) nxt += stride[j];
      if (cur + 1 < dp[nxt]) dp[nxt] = cur + 1;
    }
  }
  return dp[n - 1];
}
