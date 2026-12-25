// NeoLibrary の Convex (neo/base/core/geo/Convex.hpp) で凸包を作り、lattice_polygon_points
// (neo/base/core/geo/lattice_polygon.hpp、sirkit の写し) で内部と境界の格子点の数を Pick の定理で求める。
// その数から、もとからある杭の本数 n を引く。入出力は NeoLibrary の Scanner と Printer。
#include <cstdint>
#include <utility>
#include <vector>
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
#include "neo/base/core/geo/Convex.hpp"
#include "neo/base/core/geo/lattice_polygon.hpp"
int main() {
  Scanner in;
  Printer out;
  int n;
  in >> n;
  std::vector<Point<std::int64_t>> points(n);
  for (auto& p : points) in >> p.x >> p.y;
  const Convex<std::int64_t> hull(std::move(points));
  std::vector<std::pair<std::int64_t, std::int64_t>> vertices;
  vertices.reserve(hull.size());
  for (const auto& p : hull) vertices.emplace_back(p.x, p.y);
  out << lattice_polygon_points(vertices).total() - static_cast<std::uint64_t>(n) << '\n';
}
