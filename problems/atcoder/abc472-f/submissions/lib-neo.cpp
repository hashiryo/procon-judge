// NeoLibrary の PolygonCentroid (neo/base/core/geo/PolygonCentroid.hpp) で、弦で切った部分多角形の重心を答える。
// 頂点は反時計回りで、頂点 u から頂点 v へ向かう直線の右側の部分は、頂点 u から v へ進む鎖が囲む部分多角形になる。
// 入出力は NeoLibrary の Scanner と Printer。
#include <vector>
#include "neo/base/core/geo/Point.hpp"
#include "neo/base/core/geo/PolygonCentroid.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
int main() {
  Scanner in;
  Printer out;
  int N, Q;
  in >> N >> Q;
  std::vector<Point<long long>> ps(N);
  for (auto &p : ps) in >> p;
  PolygonCentroid<long long> pc(ps);
  out.fixed(15);
  for (int j = 0; j < Q; ++j) {
    int u, v;
    in >> u >> v;
    const auto c = pc.centroid(u - 1, v - 1);
    out << c.x << ' ' << c.y << '\n';
  }
}
