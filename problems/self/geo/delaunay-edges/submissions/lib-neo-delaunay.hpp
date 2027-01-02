#pragma once
// NeoLibrary の delaunay_edges (neo/algo/compute/geo/delaunay_edges.hpp) を呼ぶ。
#include <array>
#include <utility>
#include <vector>
#include "neo/algo/compute/geo/delaunay_edges.hpp"

struct Solver {
  std::vector<Point<long long>> ps;
  std::vector<std::pair<int, int>> es;
  explicit Solver(const std::vector<std::array<long long, 2>> &p) : ps(p.size()) {
    for (size_t i = 0; i < p.size(); ++i) ps[i] = Point<long long>(p[i][0], p[i][1]);
  }
  void run() { es = delaunay_edges(ps); }
  std::vector<std::pair<int, int>> edges() const { return es; }
};
