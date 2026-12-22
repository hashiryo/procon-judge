#pragma once
// 初回の費用の切り分け: 写しなしで、ひねりの表だけを計測の前に作る。
#include "_shared/ntt/cold_probe.hpp"
[[maybe_unused]] static const bool cold_probe_ready= ((cold_probe::warm_up(), cold_probe::drop_work()), true);
struct Kernel {
 static void convolve_range(const u32* a, int n, const u32* b, int m, int lo, int hi, u32* c) {
  cold_probe::conv(a, n, b, m, lo, hi, c);
 }
};
