// NeoLibrary の largest_grid_rectangle (neo/algo/optimize/sequence/largest_rectangle.hpp、sirkit の写し) を使う。マスは読みながら
// 渡す。入出力は NeoLibrary の Scanner と Printer。中身は同じ問題の写し sirkit.cpp と同じ。
#include "neo/algo/optimize/sequence/largest_rectangle.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
int main() {
  Scanner in;
  Printer out;
  std::size_t h, w;
  in >> h >> w;
  const auto ans = largest_grid_rectangle(h, w, [&](std::size_t, std::size_t) {
    int c;
    in >> c;
    return c == 0;
  });
  out << ans.area << '\n';
}
