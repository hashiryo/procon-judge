#pragma once
// 期待出力を作る参照実装 (ライブラリを読まない)。盤を左上から順に見て最初の空きマスを選び、
// そこにまだ使っていないタイルを 2 つの向き (A x B と B x A) で置けるだけ置いて再帰する。
// 最初の空きマス (r, c) より前の行と左のマスは埋まっているので、そこを覆うタイルの左上は
// (r, c) でなければならない。使わないタイルがあってよいので、全部埋まった時点で true。
#include <utility>
#include <vector>

inline bool solve(int H, int W, const std::vector<std::pair<int, int>> &tiles) {
  const int N = (int)tiles.size();
  const int M = H * W;
  std::vector<char> board(M, 0), used(N, 0);
  auto dfs = [&](auto &&self) -> bool {
    int p = 0;
    while (p < M && board[p]) ++p;
    if (p == M) return true;
    const int r = p / W, c = p % W;
    for (int i = 0; i < N; ++i) {
      if (used[i]) continue;
      const int a = tiles[i].first, b = tiles[i].second;
      for (int t = 0; t < 2; ++t) {
        const int h = t ? b : a, w = t ? a : b;
        if (t && a == b) break;
        if (r + h > H || c + w > W) continue;
        bool ok = true;
        for (int dr = 0; dr < h && ok; ++dr)
          for (int dc = 0; dc < w; ++dc)
            if (board[(r + dr) * W + c + dc]) ok = false;
        if (!ok) continue;
        for (int dr = 0; dr < h; ++dr)
          for (int dc = 0; dc < w; ++dc) board[(r + dr) * W + c + dc] = 1;
        used[i] = 1;
        if (self(self)) return true;
        used[i] = 0;
        for (int dr = 0; dr < h; ++dr)
          for (int dc = 0; dc < w; ++dc) board[(r + dr) * W + c + dc] = 0;
      }
    }
    return false;
  };
  return dfs(dfs);
}
