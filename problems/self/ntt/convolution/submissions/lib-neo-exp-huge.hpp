#pragma once
// 初回の費用の切り分け: 写しなしで、2 MB 以上の作業の配列を 2 MB 境界に置いて MADV_HUGEPAGE を頼む。
#include "_shared/ntt/cold_probe.hpp"
struct Kernel {
 static void convolve_range(const u32* a, int n, const u32* b, int m, int lo, int hi, u32* c) {
  cold_probe::place(cold_probe::cyclic_len(n, m), 1 << 21, 1 << 21, 14);
  cold_probe::conv(a, n, b, m, lo, hi, c);
 }
};
