#pragma once
// 試作：NeoLibrary の compose_inv.hpp の、[x^m] f^i をまとめて出す段を _shared/ntt/leaf/compose_leaf.hpp に替えた写し。
#include "_shared/ntt/leaf/compose_leaf.hpp"
#include "neo/base/core/poly/compose_inv.hpp"

// f の合成の逆 g の先頭 n 項 (g[0] = 0)。f(0) = 0、f'(0) != 0。
template <class Conv= convolve_internal::Auto, class K>
std::vector<K> compose_inv_leaf(const std::vector<K>& f, int n) {
 assert(n >= 1 && !f.empty() && f[0] == K());
 std::vector<K> g(n, K());
 if (n == 1) return g;
 assert(int(f.size()) >= 2 && f[1] != K());
 const int m= n - 1;  // 求める最大次数
 const K c= f[1], ci= c.inv();
 std::vector<K> fn(n, K());  // f を f'(0) で割る。n 次以上は使わない
 for (int i= 1; i <= m && i < int(f.size()); ++i) fn[i]= f[i] * ci;
 if (m < 64) return compose_inv<Conv>(f, n);
 const std::vector<K> A= compose_leaf::pow_coef(fn, m, m);
 // C(x) = Σ_{i=1..m} (m A_i / i) x^{m-i} = (g/x)^{-m} の先頭 m 項 (の逆順)。
 std::vector<K> C(m);
 for (int i= 1; i <= m; ++i) C[m - i]= K(m) * A[i] / K(i);
 // g/x = C^{-1/m}。
 const unsigned long long e= (unsigned long long)K::mod() - (unsigned long long)K(m).inv().val();
 const std::vector<K> D= fps::pow<Conv>(C, e, m);
 // g = x D。正規化を戻す (g_i *= c^{-i})。
 K pw= K(1);
 for (int i= 1; i < n; ++i) pw*= ci, g[i]= D[i - 1] * pw;
 return g;
}
