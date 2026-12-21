#pragma once
#include <vector>
#include "neo/base/ds/seq/DynamicLIS.hpp"

// NeoLibrary の DynamicLIS で、各操作のあとの LIS の長さを返す。
inline std::vector<int> solve(int n, const std::vector<Op>& ops) {
  DynamicLIS ds(n);
  std::vector<int> res;
  res.reserve(ops.size());
  for (const auto& op : ops) {
    if (op.type == 1)
      ds.insert(op.pos, op.x);
    else if (op.type == 2)
      ds.erase(op.pos);
    else
      ds.replace(op.pos, op.x);
    res.push_back(ds.lis_length());
  }
  return res;
}
