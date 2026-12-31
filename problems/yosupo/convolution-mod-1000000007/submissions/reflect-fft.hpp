#pragma once
// gen740 の Reflect の形の複素 FFT の核 (_shared/ntt/reflect_fft.hpp) をハーネスの形に合わせる。
// 実部と虚部の 2 本の実 FFT に分けて式 (12) で戻し、回転の和と差を式 (13) の共有で作る。
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/convolve.hpp"
#include "_shared/ntt/reflect_fft.hpp"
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
