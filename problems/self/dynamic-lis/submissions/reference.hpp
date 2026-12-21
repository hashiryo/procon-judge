#pragma once
// 期待出力を作る参照実装 (ライブラリを読まない)。各操作で列を持ち直し、patience sorting で
// 厳密増加の最長部分列 (LIS) の長さを数え直す。O(q * n log n)。
#include <algorithm>
#include <vector>

inline std::vector<int> solve(int n, const std::vector<Op>& ops) {
  (void)n;
  std::vector<int> a;
  std::vector<int> res;
  res.reserve(ops.size());
  std::vector<int> tails;
  for (const auto& op : ops) {
    if (op.type == 1) {
      a.insert(a.begin() + op.pos, op.x);
    } else if (op.type == 2) {
      a.erase(a.begin() + op.pos);
    } else {
      a[op.pos] = op.x;
    }
    tails.clear();
    for (int x : a) {
      auto it = std::lower_bound(tails.begin(), tails.end(), x);
      if (it == tails.end())
        tails.push_back(x);
      else
        *it = x;
    }
    res.push_back((int)tails.size());
  }
  return res;
}
