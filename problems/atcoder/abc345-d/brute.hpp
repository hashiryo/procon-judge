#pragma once
// pj testdata crosscheck の愚直解。タイルの置き方 (覆うマスの集合とタイルの番号) を全部の行として
// 作り、行の部分集合をすべて試して、全マスをちょうど 1 回、同じタイルを高々 1 回覆うものがあるかを
// 見る。小さい入力 (seed 1000 以上、H * W <= 18、行 <= 18) だけを想定する。
#include <cassert>
#include <utility>
#include <vector>

inline bool solve(int H, int W, const std::vector<std::pair<int, int>> &tiles) {
  const int N = (int)tiles.size();
  assert(H * W <= 18);
  std::vector<unsigned long long> masks;
  for (int i = 0; i < N; ++i) {
    const int a = tiles[i].first, b = tiles[i].second;
    for (int t = 0; t < 2; ++t) {
      const int h = t ? b : a, w = t ? a : b;
      if (t && a == b) break;
      for (int r = 0; r + h <= H; ++r)
        for (int c = 0; c + w <= W; ++c) {
          unsigned long long m = 1ull << (H * W + i);
          for (int dr = 0; dr < h; ++dr)
            for (int dc = 0; dc < w; ++dc) m |= 1ull << ((r + dr) * W + c + dc);
          masks.push_back(m);
        }
    }
  }
  const int R = (int)masks.size();
  assert(R <= 18);
  const unsigned long long full = (1ull << (H * W)) - 1;
  for (unsigned long long s = 0; s < (1ull << R); ++s) {
    unsigned long long m = 0;
    bool ok = true;
    for (int i = 0; i < R && ok; ++i)
      if (s >> i & 1) {
        if (m & masks[i]) ok = false;
        m |= masks[i];
      }
    if (ok && (m & full) == full) return true;
  }
  return false;
}
