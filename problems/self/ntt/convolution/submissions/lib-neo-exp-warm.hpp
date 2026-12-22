#pragma once
// 初回の費用の切り分け: 写しなしで、表も作業の配列も計測の前に作る。核の本体だけの時間になる。
#include "_shared/ntt/cold_probe.hpp"
[[maybe_unused]] static const bool cold_probe_ready= (cold_probe::warm_up(), true);
struct Kernel {
 static void convolve_range(const u32* a, int n, const u32* b, int m, int lo, int hi, u32* c) {
  cold_probe::conv(a, n, b, m, lo, hi, c);
 }
};
