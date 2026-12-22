#pragma once
// NeoLibrary の複素 FFT の核 (neo/base/core/convolve/fft.hpp) を実行時の合成数 (ZMod<0>) で回す。
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/convolve.hpp"
#include "neo/base/core/convolve/fft.hpp"
struct Kernel {
 using Z= ZMod<0>;
 static void convolve_range(const u32* a, int n, const u32* b, int m, int lo, int hi, u32* c, u32 mod) {
  Z::set_mod(mod);
  static std::vector<Z> pa, pb, pc;
  pa.resize(n);
  for (int i= 0; i < n; ++i) pa[i]= Z::raw(a[i]);
  pc.resize(hi - lo);
  if (a == b && n == m) {
   ::convolve_range<Fft>(pa.data(), n, pa.data(), m, lo, hi, pc.data());
  } else {
   pb.resize(m);
   for (int i= 0; i < m; ++i) pb[i]= Z::raw(b[i]);
   ::convolve_range<Fft>(pa.data(), n, pb.data(), m, lo, hi, pc.data());
  }
  for (int i= 0; i < hi - lo; ++i) c[i]= pc[i].val();
 }
};
