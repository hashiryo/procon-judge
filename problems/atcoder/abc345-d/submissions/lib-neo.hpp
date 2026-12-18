#pragma once
#include "neo/algo/optimize/cover/exact_cover.hpp"

// 盤のマスを主の列 (H * W 列)、タイルを従の列 (N 列) にして exact cover にする。
// 行はタイル 1 枚の置き方 (覆うマスと、そのタイルの従の列)。out が false を返すと探索が
// 止まるので、最初の被覆が見つかった時点で終わる。
inline bool solve(int H, int W, const std::vector<std::pair<int, int>> &tiles) {
  const int N = (int)tiles.size();
  std::vector<std::vector<int>> rows;
  for (int i = 0; i < N; ++i) {
    const int a = tiles[i].first, b = tiles[i].second;
    for (int t = 0; t < 2; ++t) {
      const int h = t ? b : a, w = t ? a : b;
      if (t && a == b) break;
      for (int r = 0; r + h <= H; ++r)
        for (int c = 0; c + w <= W; ++c) {
          std::vector<int> row;
          row.reserve(h * w + 1);
          for (int dr = 0; dr < h; ++dr)
            for (int dc = 0; dc < w; ++dc) row.push_back((r + dr) * W + c + dc);
          row.push_back(H * W + i);
          rows.push_back(row);
        }
    }
  }
  bool found = false;
  exact_cover(H * W, N, rows, [&](const std::vector<int> &) -> bool {
    found = true;
    return false;
  });
  return found;
}
