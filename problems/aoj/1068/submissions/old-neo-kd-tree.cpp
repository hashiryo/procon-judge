// 比べる相手。NeoLibrary の 2026-12-30 までの KdTree (_shared/old-neo/KdTree.hpp に写し) を使う。
// NeoLibrary の KdTree (neo/base/ds/kd/KdTree.hpp) で長方形の最小を引く。今の Library の lib.cpp を NeoLibrary に写した形。
// 入出力は NeoLibrary の Scanner と Printer。
#include <algorithm>
#include <array>
#include <vector>
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
#include "_shared/old-neo/KdTree.hpp"
struct RminQ {
  using T = int;
  static T ti() { return 0x7fffffff; }
  static T op(T l, T r) { return std::min(l, r); }
};
int main() {
  Scanner in;
  Printer out;
  for (int r, c, q; in >> r >> c >> q && r;) {
    std::vector<std::array<int, 2>> pt;
    std::vector<int> v;
    pt.reserve(r * c), v.reserve(r * c);
    for (int i = 0; i < r; ++i)
      for (int j = 0; j < c; ++j) {
        int g;
        in >> g;
        pt.push_back({i, j}), v.push_back(g);
      }
    old_neo::KdTree<int, 2, RminQ> kdt(pt, v);
    while (q--) {
      int r1, c1, r2, c2;
      in >> r1 >> c1 >> r2 >> c2;
      out << kdt.prod({r1, c1}, {r2 + 1, c2 + 1}) << '\n';
    }
  }
}
