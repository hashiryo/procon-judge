#pragma once
// NeoLibrary の複素 FFT の核 (neo/base/core/convolve/fft.hpp) をハーネスの形に合わせる。
#include "neo/base/core/convolve/convolve.hpp"
#include "neo/base/core/convolve/fft.hpp"
inline vector<u64> run(const vector<u64>& a, const vector<u64>& b) {
 if (a.empty() || b.empty()) return {};
 return convolve<Fft>(a, b);
}
