#pragma once
// 愚直解 (突き合わせ用)。各クエリの区間を二重に回して数える。
#include <utility>
#include <vector>
inline std::vector<long long> run(const std::vector<int> &a, const std::vector<std::pair<int, int>> &qs) {
  std::vector<long long> ans;
  ans.reserve(qs.size());
  for (auto [l, r] : qs) {
    long long c = 0;
    for (int i = l; i < r; ++i)
      for (int j = i + 1; j < r; ++j)
        if (a[i] > a[j]) ++c;
    ans.push_back(c);
  }
  return ans;
}
