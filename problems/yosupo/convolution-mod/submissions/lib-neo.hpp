#pragma once
#include "../common.hpp"
// NeoLibrary の既定の核 (neo/base/core/convolve/ntt.hpp、AVX2) の畳み込みを yosupo の口で呼ぶ。
// ZMod は u32 を 1 つだけ持つので、入力と出力の列をそのまま ZMod の列として渡し、写しを作らない。
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/convolve.hpp"
#include "neo/base/core/convolve/ntt.hpp"
inline std::vector<u32> run(const std::vector<u32>& a, const std::vector<u32>& b) {
 using K= ZMod<998244353>;
 static_assert(sizeof(K) == sizeof(u32));
 const int n= (int)a.size(), m= (int)b.size();
 if (!n || !m) return {};
 std::vector<u32> c(n + m - 1);
 K* const r= reinterpret_cast<K*>(c.data());
 convolve_range(reinterpret_cast<const K*>(a.data()), n, reinterpret_cast<const K*>(b.data()), m, 0, n + m - 1, r);
 for (int k= 0; k < n + m - 1; ++k) c[k]= r[k].val();
 return c;
}
