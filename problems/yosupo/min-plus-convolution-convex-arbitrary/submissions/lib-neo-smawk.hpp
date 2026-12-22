#pragma once
#include "pj.hpp"
#include "neo/base/core/util/smawk.hpp"

// NeoLibrary の SMAWK (neo/base/core/util/smawk.hpp) に、値の関数 a[k - j] + b[j] を渡す。
// 範囲の外は最大値を返す。評価の回数は分割統治より少ないが、1 回あたりが重い。
struct Solver {
  vector<i64> a, b, c;

  Solver(const vector<i64> &a, const vector<i64> &b) : a(a), b(b) {}

  void run() {
    const int n = a.size(), m = b.size();
    const auto value = [&](int k, int j) -> i64 { return k < j || k - j >= n ? std::numeric_limits<i64>::max() : a[k - j] + b[j]; };
    const vector<int> p = smawk<i64>(n + m - 1, m, value);
    c.resize(n + m - 1);
    for (int k = 0; k < n + m - 1; ++k) c[k] = a[k - p[k]] + b[p[k]];
  }

  const vector<i64> &answer() const { return c; }
};
