#pragma once
// NeoLibrary の RangeMode<int> (neo/base/ds/range/RangeMode.hpp。値の分布で道を選ぶ) を呼ぶだけの薄い包み。
#include <array>
#include <vector>

#include "pj.hpp"
#include "neo/base/ds/range/RangeMode.hpp"

struct Solver {
 RangeMode<int> mode;

 explicit Solver(const std::vector<int>& a): mode(a) {}

 std::array<int, 2> query(int l, int r) {
  const auto [value, count]= mode.query(l, r);
  return {value, count};
 }
};
