#pragma once
// 愚直解 (突き合わせ用)。品物の部分集合を全部試す。n <= 20 ほど。
#include <vector>
inline long long run(const std::vector<long long> &v, const std::vector<long long> &w, long long cap) {
  const int n = int(v.size());
  long long best = 0;
  for (int s = 0; s < (1 << n); ++s) {
    long long sw = 0, sv = 0;
    for (int i = 0; i < n; ++i)
      if (s >> i & 1) sw += w[i], sv += v[i];
    if (sw <= cap && sv > best) best = sv;
  }
  return best;
}
