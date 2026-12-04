#pragma once
// seaweed の行を NeoLibrary の WaveletMatrix<int, false> (neo/base/ds/range/WaveletMatrix.hpp) に載せ、
// [l, n) の r 未満の数を count_lt で数える版。構築は _shared/seaweed/seaweed.hpp (reference と同じ)。
// 行の値は 0 以上 n 以下なので、値を詰め直さない Compress = false の形が使える。
#include <vector>

#include "pj.hpp"
#include "neo/base/ds/range/WaveletMatrix.hpp"
#include "_shared/seaweed/seaweed.hpp"

struct Solver {
  int n;
  WaveletMatrix<int, false> wm;

  explicit Solver(const std::vector<int> &p) : n((int)p.size()), wm(seaweed_impl::build(p)) {}

  int query(int l, int r) { return (r - l) - wm.count_lt(l, n, r); }
};
