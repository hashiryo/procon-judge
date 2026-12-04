#pragma once
// seaweed の行を doubling (problems/_shared/seaweed_fast/seaweed_fast.hpp) で作り、
// NeoLibrary の WaveletMatrix<int, false> に載せる版。数え方は
//   LIS(P[l, r)) = #{i in [0, r) : row[i] <= l} - l
// で、行の値は 0 以上 N 以下なので count_le で数えられる。lib-neo-wm.hpp と数え方は同じで、
// 行の作り方だけが違う。
#include <vector>

#include "pj.hpp"
#include "neo/base/ds/range/WaveletMatrix.hpp"
#include "_shared/seaweed_fast/seaweed_fast.hpp"

struct Solver {
  int n;
  WaveletMatrix<int, false> wm;

  explicit Solver(const std::vector<int> &p) : n((int)p.size()), wm(seaweed_fast_impl::build(p)) {}

  int query(int l, int r) { return wm.count_le(0, r, l) - l; }
};
