#pragma once
// NeoLibrary の今の既定の核 (neo/base/core/convolve/ntt.hpp の Ntt)。_shared の試作と同じ口で呼ぶ。
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/ntt.hpp"
struct Kernel {
 using Z= ZMod<998244353>;
 static void dft(u32* a, int n) {
  static std::vector<Z> buf;
  if ((int)buf.size() < n) buf.resize(n);
  for (int i= 0; i < n; ++i) buf[i]= Z::raw(a[i]);
  Ntt::dft<998244353>(buf.data(), n);
  for (int i= 0; i < n; ++i) a[i]= buf[i].val();
 }
 static void idft(u32* a, int n) {
  static std::vector<Z> buf;
  if ((int)buf.size() < n) buf.resize(n);
  for (int i= 0; i < n; ++i) buf[i]= Z::raw(a[i]);
  Ntt::idft<998244353>(buf.data(), n);
  for (int i= 0; i < n; ++i) a[i]= buf[i].val();
 }
 static void dft_doubling(u32* a, int n) {
  static std::vector<Z> buf;
  if ((int)buf.size() < 2 * n) buf.resize(2 * n);
  for (int i= 0; i < n; ++i) buf[i]= Z::raw(a[i]);
  Ntt::dft_doubling<998244353>(buf.data(), n);
  for (int i= 0; i < 2 * n; ++i) a[i]= buf[i].val();
 }
};
