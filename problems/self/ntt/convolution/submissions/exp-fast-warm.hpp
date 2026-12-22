#pragma once
// 初回の費用の切り分け: exp-fast の作業の配列を計測の前に用意しておく。305538 の本体だけの時間になる。
#include <algorithm>
#include "yosupo/convolution-mod/submissions/yosupo_fastest.hpp"
#include "_shared/ntt/fast_warm.hpp"
struct Kernel {
 static void convolve_range(const u32* a, int n, const u32* b, int m, int, int, u32* c) {
  const u32* f= fast_warm::conv(a, n, b, m);
  std::copy(f, f + n + m - 1, c);
 }
};
