#pragma once
// reflect_dif_fft.hpp (gen740 の Reflect の形の複素 FFT を in-place の DIF/DIT に組み替えた核) の順変換と逆変換の往復を測る。
// 実数列 a を複素 1 本の実部に詰めて dif_R し、untangle で compact な半分のスペクトルにする。
// untangle の逆と dit_R で戻し、n で割って四捨五入する。
#include "neo/base/core/util/simd.hpp"
#include "_shared/ntt/reflect_dif_fft.hpp"
struct Kernel {
 static void roundtrip(u32* a, int n) {
  using namespace reflect_dif_internal;
  const int bits= __builtin_ctz(unsigned(n));
  TrigTables ts;
  ts.build(bits);
  const Pairing& P= get_pairing(bits);
  Vec mem((size_t)2 * n), S((size_t)n);
  for (int i= 0; i < n; ++i) mem[i]= double(a[i]), mem[n + i]= 0.0;
  dif_R(mem.data(), n, 0, 1, n, 1, ts);
  untangle_one(mem.data(), P, S.data());
  untangle_inv_zero(S.data(), P, mem.data());
  dit_R(mem.data(), n, 0, 1, n, 1, ts);
  const double invn= 1.0 / double(n);
  for (int i= 0; i < n; ++i) a[i]= u32(std::llround(mem[i] * invn));
 }
};
