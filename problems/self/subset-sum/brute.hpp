#pragma once
// 愚直解。部分集合を全部試す。n <= 20 くらいまで。
#include <vector>
inline std::vector<std::vector<int>> solve(const std::vector<int>& a, const std::vector<int>& xs) {
  const int n = int(a.size());
  std::vector<std::vector<int>> r;
  for (int x : xs) {
    std::vector<int> best{-1};
    for (int t = 0; t < 1 << n; ++t) {
      int s = 0;
      for (int i = 0; i < n; ++i)
        if (t >> i & 1) s += a[i];
      if (s != x) continue;
      best.clear();
      for (int i = 0; i < n; ++i)
        if (t >> i & 1) best.push_back(i);
      break;
    }
    r.push_back(best);
  }
  return r;
}
