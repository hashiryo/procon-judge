#pragma once
// 初回の費用の切り分け: u32 と ZMod の間の写しをなくす。
#include "_shared/ntt/cold_probe.hpp"
struct Kernel {
 static void convolve_range(const u32* a, int n, const u32* b, int m, int lo, int hi, u32* c) {
  cold_probe::conv(a, n, b, m, lo, hi, c);
 }
};
