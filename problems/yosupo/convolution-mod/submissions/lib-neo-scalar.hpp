#pragma once
#include "../common.hpp"
// NeoLibrary のスカラーの核 (neo/base/core/convolve/ntt_scalar.hpp) を名指しした畳み込み。
// 閉包が小さく、Codeforces のソースの上限 64 KB に収まる形。
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/convolve.hpp"
#include "neo/base/core/convolve/ntt_scalar.hpp"
inline std::vector<u32> run(const std::vector<u32>& a, const std::vector<u32>& b) {
 using K= ZMod<998244353>;
 const int n= (int)a.size(), m= (int)b.size();
 if (!n || !m) return {};
 std::vector<K> fa(n), fb(m);
 for (int i= 0; i < n; ++i) fa[i]= K::raw(a[i]);
 for (int i= 0; i < m; ++i) fb[i]= K::raw(b[i]);
 const auto fc= convolve<NttScalar>(fa, fb);
 std::vector<u32> c(fc.size());
 for (std::size_t i= 0; i < fc.size(); ++i) c[i]= fc[i].val();
 return c;
}
