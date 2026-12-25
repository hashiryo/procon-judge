#pragma once
#include "pj.hpp"

// 実験: fenwick.hpp に、2 の冪の間隔の読み書きがキャッシュの同じ組に集まらないよう、1024 個ごとに 1 個の隙間を
// 入れた版 (添字 i を i + (i >> 10) に置く)。sirkit の長方形の和の Fenwick 木は 16 バイトの節で i >> 10 を使う。
// 8 バイトの値では、4 KiB (512 個) 離れた位置どうしが 1 行 (64 バイト) 以上ずれるのは i >> 6 から。
struct Solver {
  int n;
  vector<i64> bit;
  static int slot(int i) { return i + (i >> 10); }

  explicit Solver(const vector<i64> &init) : n((int)init.size()), bit(slot((int)init.size()) + 1) {
    for (int i = 0; i < n; ++i) bit[slot(i)] = init[i];
    for (int i = 1; i <= n; ++i) {
      int j = i + (i & -i);
      if (j <= n) bit[slot(j - 1)] += bit[slot(i - 1)];
    }
  }

  void add(int p, i64 x) {
    for (int i = p + 1; i <= n; i += i & -i) bit[slot(i - 1)] += x;
  }

  i64 prefix(int r) {
    i64 s = 0;
    for (int i = r; i > 0; i -= i & -i) s += bit[slot(i - 1)];
    return s;
  }

  i64 sum(int l, int r) { return prefix(r) - prefix(l); }
};
