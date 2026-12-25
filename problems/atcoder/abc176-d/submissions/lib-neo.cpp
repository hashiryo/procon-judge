// NeoLibrary の zero_one_bfs (neo/algo/optimize/path/zero_one_bfs.hpp、sirkit の写し) を使う。隣の道への移動を
// 重み 0、5×5 の範囲の道への移動を重み 1 の辺にして、始点からの最短距離を求める。入出力は NeoLibrary の Scanner と Printer。
#include <cstdlib>
#include <string>
#include <vector>
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
#include "neo/algo/optimize/path/zero_one_bfs.hpp"
int main() {
  Scanner in;
  Printer out;
  int h, w, sy, sx, ty, tx;
  in >> h >> w >> sy >> sx >> ty >> tx;
  std::vector<std::string> grid(h);
  in >> grid;
  const auto result= zero_one_bfs(h * w, (sy - 1) * w + sx - 1, [&](int v, auto visit) {
    const int y= v / w, x= v % w;
    for (int dy= -2; dy <= 2; ++dy)
      for (int dx= -2; dx <= 2; ++dx) {
        const int ny= y + dy, nx= x + dx;
        if (ny >= 0 && ny < h && nx >= 0 && nx < w && grid[ny][nx] == '.')
          visit(ny * w + nx, std::abs(dy) + std::abs(dx) == 1 ? 0 : 1);
      }
  });
  out << result.distance[(ty - 1) * w + tx - 1] << '\n';
}
