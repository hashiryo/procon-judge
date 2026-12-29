// NeoLibrary の GridSegmentTree2D (格子の密な 2 次元セグメント木) で、長方形の最小を引く。
#include <algorithm>
#include <limits>
#include <vector>
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
#include "neo/base/ds/2d/GridSegmentTree2D.hpp"
struct Min {
  using T = int;
  static T ti() { return std::numeric_limits<int>::max(); }
  static T op(T a, T b) { return std::min(a, b); }
};
int main() {
  Scanner in;
  Printer out;
  for (int h, w, q; in >> h >> w >> q && h;) {
    std::vector<int> a(h * w);
    in >> a;
    const GridSegmentTree2D<Min> t(h, w, [&](int i, int j) { return a[i * w + j]; });
    while (q--) {
      int u, l, d, r;
      in >> u >> l >> d >> r;
      out << t.prod(u, l, d + 1, r + 1) << '\n';
    }
  }
}
