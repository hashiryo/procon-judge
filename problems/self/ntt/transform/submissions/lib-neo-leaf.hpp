#pragma once
// dft と idft を、畳み込みと同じ葉の変換 (x^8 - w の余り) と、葉の中の長さ 8 の DFT に分けて組み直した試作。
// 長さ 128 未満は今の版で回す。
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "_shared/ntt/leaf/simd.hpp"
struct Kernel {
 using Z= ZMod<998244353>;
 static void dft(u32* a, int n) {
  static std::vector<Z> buf;
  if ((int)buf.size() < n) buf.resize(n);
  for (int i= 0; i < n; ++i) buf[i]= Z::raw(a[i]);
  if (n < 128) NttSimd::dft<998244353>(buf.data(), n);
  else ntt_internal::dft_new<998244353>(buf.data(), n);
  for (int i= 0; i < n; ++i) a[i]= buf[i].val();
 }
 static void idft(u32* a, int n) {
  static std::vector<Z> buf;
  if ((int)buf.size() < n) buf.resize(n);
  for (int i= 0; i < n; ++i) buf[i]= Z::raw(a[i]);
  if (n < 128) NttSimd::idft<998244353>(buf.data(), n);
  else ntt_internal::idft_new<998244353>(buf.data(), n);
  for (int i= 0; i < n; ++i) a[i]= buf[i].val();
 }
};
