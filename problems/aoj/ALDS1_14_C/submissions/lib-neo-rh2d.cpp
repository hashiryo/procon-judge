// NeoLibrary の 2 次元のローリングハッシュ (neo/base/ds/string/RollingHash2D.hpp) で、格子の中で模様と同じ部分長方形の
// 左上を行優先の順に全部出力する。同じ問題の lib-neo.cpp は find_grid_pattern を使う。入出力は NeoLibrary の
// Scanner と Printer。
#include <cstdint>
#include <string>
#include <vector>
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
#include "neo/base/ds/string/RollingHash2D.hpp"
int main() {
  Scanner in;
  Printer out;
  int h, w;
  in >> h >> w;
  std::vector<std::string> text(h);
  for (auto &row : text) in >> row;
  int r, c;
  in >> r >> c;
  std::vector<std::string> pat(r);
  for (auto &row : pat) in >> row;
  RollingHash2D rh(text), rp(pat);
  const std::uint64_t ph = rp.get(0, r, 0, c);
  for (int x = 0; x + r <= h; ++x)
    for (int y = 0; y + c <= w; ++y)
      if (rh.get(x, x + r, y, y + c) == ph) out << x << ' ' << y << '\n';
}
