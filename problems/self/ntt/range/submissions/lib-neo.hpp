#pragma once
// NeoLibrary の今の既定の核 (neo/base/core/convolve/ntt.hpp の Ntt)。_shared の試作と同じ口で呼ぶ。
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/ntt.hpp"
struct Kernel {
 using Z= ZMod<998244353>;
 static void convolve_range(const u32* a, int n, const u32* b, int m, int lo, int hi, u32* c) {
  static std::vector<Z> pa, pb, pc;
  pa.resize(n);
  for (int i= 0; i < n; ++i) pa[i]= Z::raw(a[i]);
  pc.resize(hi - lo);
  if (a == b && n == m) {
   Ntt::convolve_range(pa.data(), n, pa.data(), n, lo, hi, pc.data());
  } else {
   pb.resize(m);
   for (int i= 0; i < m; ++i) pb[i]= Z::raw(b[i]);
   Ntt::convolve_range(pa.data(), n, pb.data(), m, lo, hi, pc.data());
  }
  for (int k= 0; k < hi - lo; ++k) c[k]= pc[k].val();
 }
};
