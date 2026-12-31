#pragma once
// complex_fft.hpp (基数 4、LF なし) の順変換と逆変換の往復。pack や点ごとの積は含めず、fwd_rec_b と
// inv_rec_b だけを回す。L 個のかたまり (1 かたまり 4 レーンの複素 4 個) の re と im に 8L 個の値が入る。
#include "neo/base/core/util/simd.hpp"
#include "_shared/ntt/complex_fft.hpp"
struct Kernel {
 static void roundtrip(u32* a, int n) {
  using namespace fft_internal;
  const int L= n >> 3;          // n = 8 L
  const int bits= __builtin_ctz(unsigned(4 * L));
  std::vector<cv> x(L);
  for (int i= 0; i < L; ++i) {
   alignas(32) double r[4], m[4];
   for (int t= 0; t < 4; ++t) r[t]= double(a[8 * i + t]), m[t]= double(a[8 * i + 4 + t]);
   x[i]= {_mm256_load_pd(r), _mm256_load_pd(m)};
  }
  cv* fx[1]= {x.data()};
  fwd_rec_b<1>(fx, 0, L, bits, 1);
  inv_rec_b<1>(fx, 0, L, bits, 1);
  const double invL= 1.0 / double(L);
  for (int i= 0; i < L; ++i) {
   alignas(32) double r[4], m[4];
   _mm256_store_pd(r, x[i].re), _mm256_store_pd(m, x[i].im);
   for (int t= 0; t < 4; ++t) a[8 * i + t]= u32(std::llround(r[t] * invL)), a[8 * i + 4 + t]= u32(std::llround(m[t] * invL));
  }
 }
};
