#pragma once
// NeoLibrary の RangeInversions (neo/base/ds/range/RangeInversions.hpp) を呼ぶ。構築も含めて run の中で行う。
#include <utility>
#include <vector>
#include "neo/base/ds/range/RangeInversions.hpp"
inline std::vector<long long> run(const std::vector<int> &a, const std::vector<std::pair<int, int>> &qs) {
  RangeInversions<int> inv(a);
  std::vector<long long> ans;
  ans.reserve(qs.size());
  for (auto [l, r] : qs) ans.push_back(inv.query(l, r));
  return ans;
}
