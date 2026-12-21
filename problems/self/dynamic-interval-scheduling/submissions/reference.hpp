#pragma once
// 期待出力を作る参照実装 (ライブラリを読まない)。各操作で入っている区間を集め、終点の順に
// 並べ替えて貪欲に数え直す。O(q * m log m) (m は生きた区間の数)。
#include <algorithm>
#include <climits>
#include <map>
#include <utility>
#include <vector>

inline std::vector<int> solve(int n, const std::vector<Op>& ops) {
  (void)n;
  std::map<std::pair<int, int>, int> cnt;  // (l, r) -> 残っている個数
  std::vector<int> res;
  res.reserve(ops.size());
  std::vector<std::pair<int, int>> iv;  // (r, l)
  for (const auto& op : ops) {
    const std::pair<int, int> key = {op.l, op.r};
    if (op.type == 1) {
      ++cnt[key];
    } else {
      auto it = cnt.find(key);
      if (--it->second == 0) cnt.erase(it);
    }
    iv.clear();
    for (const auto& [k, c] : cnt)
      for (int t = 0; t < c; ++t) iv.push_back({k.second, k.first});
    std::sort(iv.begin(), iv.end());
    int ans = 0;
    long long last = LLONG_MIN;
    for (const auto& [r, l] : iv)
      if (l >= last) last = r, ++ans;
    res.push_back(ans);
  }
  return res;
}
