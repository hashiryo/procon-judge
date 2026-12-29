#pragma once
// RangeXorBasis の書き比べ: u32 の値で、写しを 16 個おきに持ち、残りの元は AVX2 で消す (B = 1 は全部の写し)。
#include "_shared/rxor/rxor.hpp"

struct Solver {
  const vector<u32> &c;
  const vector<pair<int, int>> &queries;
  vector<u32> ans;
  Solver(const vector<u32> &c, const vector<pair<int, int>> &queries) : c(c), queries(queries) {}

  void run() {
    const RangeXorBasisB<16> basis(c);
    ans.reserve(queries.size());
    for (const auto &[l, r] : queries) ans.push_back(basis.max_xor(l, r));
  }

  const vector<u32> &answers() const { return ans; }
};
