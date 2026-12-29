#pragma once
// NeoLibrary の RangeXorBasis (値は u32)。構築と問いの両方を測る。
#include "neo/base/core/linalg/XorBasis.hpp"

struct Solver {
  const vector<u32> &c;
  const vector<pair<int, int>> &queries;
  vector<u32> ans;
  Solver(const vector<u32> &c, const vector<pair<int, int>> &queries) : c(c), queries(queries) {}

  void run() {
    const RangeXorBasis<u32> basis(c);
    ans.reserve(queries.size());
    for (const auto &[l, r] : queries) ans.push_back(basis.max_xor(l, r));
  }

  const vector<u32> &answers() const { return ans; }
};
