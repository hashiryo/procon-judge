#pragma once
// NeoLibrary の今の既定の核 (neo/base/core/convolve/ntt.hpp の Ntt)。_shared の試作と同じ口で呼ぶ。
// ZMod は u32 を 1 つだけ持つので、列をそのまま ZMod の列として渡し、写しを作らない。
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/ntt.hpp"
struct Kernel {
 using Z= ZMod<998244353>;
 static_assert(sizeof(Z) == sizeof(u32));
 static void convolve_range(const u32* a, int n, const u32* b, int m, int lo, int hi, u32* c) {
  Z* const r= reinterpret_cast<Z*>(c);
  Ntt::convolve_range(reinterpret_cast<const Z*>(a), n, reinterpret_cast<const Z*>(b), m, lo, hi, r);
  for (int k= 0; k < hi - lo; ++k) c[k]= r[k].val();
 }
};
