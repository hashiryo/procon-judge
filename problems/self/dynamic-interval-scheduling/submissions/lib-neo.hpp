#pragma once
#include <cstdint>
#include <unordered_map>
#include <vector>
#include "neo/algo/optimize/sequence/dynamic_interval_scheduling.hpp"

// NeoLibrary の DynamicIntervalScheduling で、各操作のあとの互いに重ならない区間の最大個数を返す。
// 削除の操作は区間 [l, r) で来るので、(l, r) ごとに取っ手の列を持ち、1 つ取り出して消す。
inline std::vector<int> solve(int n, const std::vector<Op>& ops) {
  DynamicIntervalScheduling ds(n);
  std::unordered_map<unsigned long long, std::vector<int>> handles;
  handles.reserve(ops.size() * 2 + 1);
  std::vector<int> res;
  res.reserve(ops.size());
  for (const auto& op : ops) {
    const unsigned long long key = (unsigned long long)(unsigned)op.l << 32 | (unsigned)op.r;
    if (op.type == 1) {
      const int h = ds.insert(op.l, op.r);
      handles[key].push_back(h);
    } else {
      auto it = handles.find(key);
      const int h = it->second.back();
      it->second.pop_back();
      if (it->second.empty()) handles.erase(it);
      ds.erase(h);
    }
    res.push_back(ds.answer());
  }
  return res;
}
