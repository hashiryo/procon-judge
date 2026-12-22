#pragma once
// NeoLibrary から外した複素 FFT の核 (_shared/ntt/complex_fft.hpp) をハーネスの形に合わせる。
#include "neo/base/core/convolve/convolve.hpp"
#include "_shared/ntt/complex_fft.hpp"
inline vector<u64> run(const vector<u64>& a, const vector<u64>& b) {
 if (a.empty() || b.empty()) return {};
 return convolve<Fft>(a, b);
}
