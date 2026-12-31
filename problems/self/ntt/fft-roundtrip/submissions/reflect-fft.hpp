#pragma once
// reflect_fft.hpp (gen740 の Reflect の形) の順変換と逆変換の往復。実数列 a を u_real で変換し、
// inv_real_half で戻す (どちらも正規化済みなので往復はそのまま a に戻る)。
#include "_shared/ntt/reflect_fft.hpp"
struct Kernel {
 static void roundtrip(u32* a, int n) {
  using namespace reflect_internal;
  const int bits= __builtin_ctz(unsigned(n));
  TrigSet ts;
  ts.build(bits);
  Vec x(n), hr(n / 2 + 1), hi(n / 2 + 1);
  for (int i= 0; i < n; ++i) x[i]= double(a[i]);
  const size_t pool_size= (size_t)n * 5 + 1024;
  Vec pool(pool_size);
  Ws ws{pool.data(), 0, pool_size};
  u_real(x.data(), bits, hr.data(), hi.data(), ws, ts);
  inv_real_half(hr.data(), hi.data(), bits, x.data(), ws, ts);
  for (int i= 0; i < n; ++i) a[i]= u32(std::llround(x[i]));
 }
};
