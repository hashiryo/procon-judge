#pragma once
// split_radix_fft.hpp (split-radix) の順変換と逆変換の往復。complex-fft.hpp と同じく 8L 個の値を
// L 個のかたまりに詰めて、fwd_sr と inv_sr だけを回す。
#include "neo/base/core/util/simd.hpp"
#include "_shared/ntt/split_radix_fft.hpp"
struct Kernel {
 static void roundtrip(u32* a, int n) {
  using namespace fft_internal;
  const int L= n >> 3;
  const int bits= __builtin_ctz(unsigned(4 * L));
  std::vector<cv> x(L);
  for (int i= 0; i < L; ++i) {
   alignas(32) double r[4], m[4];
   for (int t= 0; t < 4; ++t) r[t]= double(a[8 * i + t]), m[t]= double(a[8 * i + 4 + t]);
   x[i]= {_mm256_load_pd(r), _mm256_load_pd(m)};
  }
  std::vector<NodeLf> tw((size_t)NODE_CNT.v[__builtin_ctz(unsigned(L))] + 1);
  build_tw(tw.data(), L, 0, bits, 1, 4);
  cv* fx[1]= {x.data()};
  fwd_sr<1>(fx, 0, L, tw.data(), 0);
  inv_sr<1>(fx, 0, L, tw.data(), 0);
  const double invL= 1.0 / double(L);
  for (int i= 0; i < L; ++i) {
   alignas(32) double r[4], m[4];
   _mm256_store_pd(r, x[i].re), _mm256_store_pd(m, x[i].im);
   for (int t= 0; t < 4; ++t) a[8 * i + t]= u32(std::llround(r[t] * invL)), a[8 * i + 4 + t]= u32(std::llround(m[t] * invL));
  }
 }
};
