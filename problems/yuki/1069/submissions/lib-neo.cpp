// NeoLibrary の k_shortest_simple_paths (neo/algo/compute/graph/k_shortest_simple_paths.hpp、sirkit の写し) を使う。
// 辺の重みを 1e9 倍した整数に直し、X から Y への単純路を重みの小さい順に K 本まで出す。
// 入出力は NeoLibrary の Scanner と Printer。
#include <cmath>
#include <cstdint>
#include <utility>
#include <vector>
#include "neo/algo/compute/graph/k_shortest_simple_paths.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
int main() {
  Scanner in;
  Printer out;
  int n, m;
  unsigned k;
  int x, y;
  in >> n >> m >> k >> x >> y;
  --x, --y;
  std::vector<std::pair<int, int>> points(n);
  for (auto &[px, py] : points) in >> px >> py;
  constexpr double kScale = 1e9;
  std::vector<ShortestPathEdge> edges;
  edges.reserve(m);
  for (int i = 0; i < m; ++i) {
    int p, q;
    in >> p >> q;
    --p, --q;
    const auto [px, py] = points[p];
    const auto [qx, qy] = points[q];
    edges.push_back({p, q, static_cast<std::uint64_t>(std::llround(std::hypot(px - qx, py - qy) * kScale))});
  }
  const std::vector<SimpleWeightedPath> paths = k_shortest_simple_paths(n, edges, x, y, k, true);
  out.fixed(9);
  for (unsigned i = 0; i < k; ++i) {
    if (i < paths.size()) out << static_cast<double>(paths[i].distance) / kScale << '\n';
    else out << -1 << '\n';
  }
}
