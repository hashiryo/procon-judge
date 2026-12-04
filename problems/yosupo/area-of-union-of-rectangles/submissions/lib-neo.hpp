#pragma once
// 長方形の和集合の面積 (走査線と、覆われた長さを持つ木)。
#include <array>
#include <vector>
#include "neo/algo/compute/geo/union_of_rectangles_area.hpp"

struct Solver {
  std::vector<std::array<long long, 4>> rects;
  long long area_ = 0;

  Solver(int n, std::vector<long long> l, std::vector<long long> d,
         std::vector<long long> r, std::vector<long long> u) {
    rects.resize(n);
    for (int i = 0; i < n; ++i) rects[i] = {l[i], d[i], r[i], u[i]};
  }

  void run() { area_ = union_of_rectangles_area(rects); }

  long long area() const { return area_; }
};
