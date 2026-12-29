#pragma once
// NeoLibrary の RangeXorBasis<u32>::offline。問いを全部先に受け取り、右端の順に基底を受けて答える。
#include "neo/base/core/linalg/XorBasis.hpp"

struct Solver {
  const vector<u32> &c;
  const vector<pair<int, int>> &queries;
  vector<u32> ans;
  Solver(const vector<u32> &c, const vector<pair<int, int>> &queries) : c(c), queries(queries) {}

  void run() {
    ans.assign(queries.size(), 0);
    RangeXorBasis<u32>::offline(c, queries, [&](int i, const XorBasis<u32> &basis) { ans[i] = basis.max_xor(); });
  }

  const vector<u32> &answers() const { return ans; }
};
