#pragma once
// pj testdata crosscheck の愚直解。各操作のあとに O(len^2) の DP で厳密増加の最長部分列の
// 長さを求める。小さい入力 (seed 1000 以上、n <= 8) だけを想定する。
#include <algorithm>
#include <cassert>
#include <vector>

inline std::vector<int> solve(int n, const std::vector<Op>& ops) {
  (void)n;
  std::vector<int> a;
  std::vector<int> res;
  res.reserve(ops.size());
  for (const auto& op : ops) {
    if (op.type == 1) {
      a.insert(a.begin() + op.pos, op.x);
    } else if (op.type == 2) {
      a.erase(a.begin() + op.pos);
    } else {
      a[op.pos] = op.x;
    }
    const int len = (int)a.size();
    std::vector<int> dp(len, 1);
    int ans = 0;
    for (int i = 0; i < len; ++i) {
      for (int j = 0; j < i; ++j)
        if (a[j] < a[i]) dp[i] = std::max(dp[i], dp[j] + 1);
      ans = std::max(ans, dp[i]);
    }
    res.push_back(ans);
  }
  return res;
}
