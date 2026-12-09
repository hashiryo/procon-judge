#pragma once
#include "../common.hpp"
// NeoLibrary の既定の核 (neo/base/core/convolve/ntt.hpp、AVX2) の畳み込みを yosupo の口で呼ぶ。
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/convolve.hpp"
#include "neo/base/core/convolve/ntt.hpp"
inline std::vector<u32> run(const std::vector<u32>& a, const std::vector<u32>& b) {
 using K= ZMod<998244353>;
 const int n= (int)a.size(), m= (int)b.size();
 if (!n || !m) return {};
 std::vector<K> fa(n), fb(m);
 for (int i= 0; i < n; ++i) fa[i]= K::raw(a[i]);
 for (int i= 0; i < m; ++i) fb[i]= K::raw(b[i]);
 const auto fc= convolve(fa, fb);
 std::vector<u32> c(fc.size());
 for (std::size_t i= 0; i < fc.size(); ++i) c[i]= fc[i].val();
 return c;
}
