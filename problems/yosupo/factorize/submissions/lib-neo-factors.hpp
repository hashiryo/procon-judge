#pragma once
// NeoLibrary の Factors (neo/base/core/nt/factors.hpp) を実行時に呼ぶ。factorize と同じ答えの並びにする。
#include "../common.hpp"
#include "neo/base/core/nt/factors.hpp"

inline vector<vector<u64>> run(const vector<u64>& qs) {
 vector<vector<u64>> ans;
 ans.reserve(qs.size());
 for (u64 x : qs) {
  vector<u64> fs;
  if (x > 1) {
   Factors f(x);
   for (auto [p, e] : f) {
    for (int k = 0; k < e; ++k) fs.push_back(p);
   }
  }
  ans.push_back(std::move(fs));
 }
 return ans;
}
