#pragma once
// NeoLibrary の regular_triangulation_edges (neo/algo/compute/geo/power_diagram.hpp) を重み 0 で呼ぶ。
#include <array>
#include <utility>
#include <vector>
#include "neo/algo/compute/geo/power_diagram.hpp"

struct Solver {
  std::vector<Point<long long>> ps;
  std::vector<long long> ws;
  std::vector<std::pair<int, int>> es;
  explicit Solver(const std::vector<std::array<long long, 2>> &p) : ps(p.size()), ws(p.size(), 0) {
    for (size_t i = 0; i < p.size(); ++i) ps[i] = Point<long long>(p[i][0], p[i][1]);
  }
  void run() { es = regular_triangulation_edges(ps, ws); }
  std::vector<std::pair<int, int>> edges() const { return es; }
};
