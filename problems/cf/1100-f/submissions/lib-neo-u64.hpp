#pragma once
// NeoLibrary の RangeXorBasis を u64 の値で使う (残りの元を AVX2 の 4 本で消す道を通る)。
#include "neo/base/core/linalg/XorBasis.hpp"

struct Solver {
  const vector<u32> &c;
  const vector<pair<int, int>> &queries;
  vector<u32> ans;
  Solver(const vector<u32> &c, const vector<pair<int, int>> &queries) : c(c), queries(queries) {}

  void run() {
    const RangeXorBasis<u64> basis(vector<u64>(c.begin(), c.end()));
    ans.reserve(queries.size());
    for (const auto &[l, r] : queries) ans.push_back(u32(basis.max_xor(l, r)));
  }

  const vector<u32> &answers() const { return ans; }
};
