#pragma once
// reflect_fft.hpp (gen740 の Reflect の形) の順変換と逆変換の往復。実数列 a を u_real で変換し、
// inv_real_half で戻す (どちらも正規化済みなので往復はそのまま a に戻る)。
#include "_shared/ntt/reflect_fft.hpp"
struct Kernel {
 static void roundtrip(u32* a, int n) {
  using namespace reflect_internal;
  const int bits= __builtin_ctz(unsigned(n));
  std::vector<double> tc(n / 2 + 2), ts(n / 2 + 2);
  build_trig(tc.data(), ts.data(), bits);
  const Trig tg{tc.data(), ts.data(), 1};
  std::vector<double> x(n), hr(n / 2 + 1), hi(n / 2 + 1);
  for (int i= 0; i < n; ++i) x[i]= double(a[i]);
  const size_t pool_size= (size_t)n * 12 + 16384;
  std::unique_ptr<double[]> pool(new double[pool_size]);
  Ws ws{pool.get(), 0, pool_size};
  u_real(x.data(), n, hr.data(), hi.data(), ws, tg);
  inv_real_half(hr.data(), hi.data(), n, x.data(), ws, tg);
  for (int i= 0; i < n; ++i) a[i]= u32(std::llround(x[i]));
 }
};
