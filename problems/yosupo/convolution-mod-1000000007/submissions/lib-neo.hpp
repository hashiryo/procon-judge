#pragma once
// NeoLibrary の畳み込み (neo/base/core/convolve/convolve.hpp の口と、多素数の CRT の核
// neo/base/core/convolve/crt.hpp) をハーネスの形に合わせる。1e9+7 は NTT に使える素数では
// ないので、NTT をいくつかの素数で回して Garner で戻す Crt を使う。
// 今の Library の lib.hpp (mylib/fft/convolve.hpp) と同じ算法。
#include "pj.hpp"
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/convolve.hpp"
#include "neo/base/core/convolve/crt.hpp"
#include "neo/base/core/convolve/ntt.hpp"
inline vector<u32> run(const vector<u32>& a, const vector<u32>& b) {
 if(a.empty() || b.empty()) return {};
 using Mint= ZMod<1000000007>;
 vector<Mint> x(a.begin(), a.end()), y(b.begin(), b.end());
 auto c= convolve<Crt>(x, y);
 size_t n= a.size() + b.size() - 1;
 c.resize(n);
 vector<u32> ret(n);
 for(size_t k= 0; k < n; ++k) ret[k]= c[k].val();
 return ret;
}
