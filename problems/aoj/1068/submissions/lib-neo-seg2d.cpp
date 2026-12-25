// NeoLibrary の SegmentTree2D (neo/base/ds/2d/SegmentTree2D.hpp、sirkit の写し、格子の密な 2 次元セグメント木) で長方形の最小を
// 引く。入出力は NeoLibrary の Scanner と Printer。中身は同じ問題の写し sirkit.cpp と同じ。
#include <algorithm>
#include <limits>
#include <span>
#include <vector>
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
#include "neo/base/ds/2d/SegmentTree2D.hpp"
int main() {
  Scanner in;
  Printer out;
  constexpr int kIdentity = std::numeric_limits<int>::max();
  const auto minimum = [](int a, int b) noexcept { return std::min(a, b); };
  for (std::size_t h, w, q; in >> h >> w >> q && h;) {
    std::vector<int> grid(h * w);
    in >> grid;
    const SegmentTree2D tree(h, w, std::span<const int>(grid), kIdentity, minimum);
    while (q--) {
      std::size_t top, left, bottom, right;
      in >> top >> left >> bottom >> right;
      out << tree.prod(top, left, bottom + 1, right + 1) << '\n';
    }
  }
}
