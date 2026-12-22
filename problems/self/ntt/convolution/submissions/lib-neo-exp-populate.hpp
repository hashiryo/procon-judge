#pragma once
// 初回の費用の切り分け: 写しなしで、128 KB 以上の作業の配列を MADV_POPULATE_WRITE で先に用意させる。
#include "_shared/ntt/cold_probe.hpp"
struct Kernel {
 static void convolve_range(const u32* a, int n, const u32* b, int m, int lo, int hi, u32* c) {
  cold_probe::place(cold_probe::cyclic_len(n, m), 4096, 1 << 17, 23);
  cold_probe::conv(a, n, b, m, lo, hi, c);
 }
};
