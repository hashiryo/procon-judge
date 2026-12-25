// NeoLibrary の sliding_window_extrema_2d (neo/base/ds/range/sliding_window_extrema.hpp、sirkit の写し) で、白の長方形の和の
// 窓の最大を O(HW) で求める。入出力は NeoLibrary の Scanner と Printer。中身は同じ問題の写し sirkit.cpp と同じ。
#include <algorithm>
#include <cstdint>
#include <functional>
#include <vector>
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
#include "neo/base/ds/range/sliding_window_extrema.hpp"
int main() {
  Scanner in;
  Printer out;
  std::size_t h, w, hb, wb, hw, ww;
  in >> h >> w >> hb >> wb >> hw >> ww;
  hw = std::min(hw, hb), ww = std::min(ww, wb);
  const std::size_t stride = w + 1;
  std::vector<std::int64_t> prefix((h + 1) * stride);
  for (std::size_t i = 1; i <= h; ++i) {
    std::int64_t row = 0;
    for (std::size_t j = 1; j <= w; ++j) {
      std::int64_t v;
      in >> v;
      row += v;
      prefix[i * stride + j] = prefix[(i - 1) * stride + j] + row;
    }
  }
  const auto sum = [&](std::size_t y, std::size_t x, std::size_t dy, std::size_t dx) {
    const auto top = y * stride, bottom = (y + dy) * stride;
    return prefix[bottom + x + dx] - prefix[bottom + x] - prefix[top + x + dx] + prefix[top + x];
  };
  std::vector white(h - hw + 1, std::vector<std::int64_t>(w - ww + 1));
  for (std::size_t y = 0; y < white.size(); ++y)
    for (std::size_t x = 0; x < white[y].size(); ++x) white[y][x] = sum(y, x, hw, ww);
  const auto worst = sliding_window_extrema_2d(white, hb - hw + 1, wb - ww + 1, std::greater<>{});
  std::int64_t score = 0;
  for (std::size_t y = 0; y < worst.size(); ++y)
    for (std::size_t x = 0; x < worst[y].size(); ++x) score = std::max(score, sum(y, x, hb, wb) - worst[y][x]);
  out << score << '\n';
}
