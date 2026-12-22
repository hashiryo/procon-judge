#pragma once
// NeoLibrary の畳み込み (neo/base/core/convolve/convolve.hpp の口と、多素数の CRT の核
// neo/base/core/convolve/crt.hpp) をハーネスの形に合わせる。1e9+7 は NTT に使える素数では
// ないので、NTT をいくつかの素数で回して Garner で戻す Crt を使う。
// 今の Library の lib.hpp (mylib/fft/convolve.hpp) と同じ算法。
// ZMod は u32 を 1 つだけ持つので、入力と出力の列をそのまま ZMod の列として渡し、写しを作らない。
#include "pj.hpp"
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/convolve.hpp"
#include "neo/base/core/convolve/crt.hpp"
#include "neo/base/core/convolve/ntt.hpp"
inline vector<u32> run(const vector<u32>& a, const vector<u32>& b) {
 using Mint= ZMod<1000000007>;
 static_assert(sizeof(Mint) == sizeof(u32));
 const int n= int(a.size()), m= int(b.size());
 if(!n || !m) return {};
 vector<u32> c(n + m - 1);
 Mint* const r= reinterpret_cast<Mint*>(c.data());
 convolve_range<Crt>(reinterpret_cast<const Mint*>(a.data()), n, reinterpret_cast<const Mint*>(b.data()), m, 0, n + m - 1, r);
 for(int k= 0; k < n + m - 1; ++k) c[k]= r[k].val();
 return c;
}
