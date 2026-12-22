#pragma once
// Codeforces の 64 KiB に収めるためのスカラーの核の版 (neo/base/core/convolve/crt_scalar.hpp) の確かめ。
// 核のほかは lib-neo.hpp と同じ。
#include "pj.hpp"
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/convolve.hpp"
#include "neo/base/core/convolve/crt_scalar.hpp"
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
