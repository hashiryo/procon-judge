#pragma once
// split-radix (共役対、Linzer–Feig の回転) の複素 FFT の核 (_shared/ntt/split_radix_fft.hpp) を
// ハーネスの形に合わせる。complex-fft.hpp (基数 4) と同じ packing で、変換の再帰だけが split-radix。
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/convolve.hpp"
#include "_shared/ntt/split_radix_fft.hpp"
inline vector<u32> run(const vector<u32>& a, const vector<u32>& b) {
 if (a.empty() || b.empty()) return {};
 using Z= ZMod<1000000007>;
 vector<Z> x(a.size()), y(b.size());
 for (size_t i= 0; i < a.size(); ++i) x[i]= Z::raw(a[i]);
 for (size_t i= 0; i < b.size(); ++i) y[i]= Z::raw(b[i]);
 const vector<Z> c= convolve<Fft>(x, y);
 vector<u32> r(c.size());
 for (size_t i= 0; i < c.size(); ++i) r[i]= c[i].val();
 return r;
}
