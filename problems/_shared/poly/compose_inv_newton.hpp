#pragma once
// 合成の逆 (実験版、Newton 法)。g = f^{<-1>} で f(g) = x (mod x^n)。f(0) = 0、f'(0) != 0。
// g を倍々に直す。m 桁の g から 2m 桁へは
//   g <- g - (f(g) - x) / f'(g)   (mod x^{2m})
// で、合成は compose (Kinoshita–Li の転置) を f と f' の 2 回呼ぶ。手間は O(M(n) log^2 n)。
// 1/g の Newton (fps::inv) と、e / f'(g) の範囲の積 (convolve_range) を段の中で使う。
#include <algorithm>
#include <cassert>
#include <vector>
#include "neo/base/core/convolve/convolve.hpp"
#include "neo/base/core/poly/compose.hpp"
#include "neo/base/core/poly/fps.hpp"

namespace compose_inv_internal {
// 合成の逆の Newton の 1 段。g は x^m まで正しいとして、x^{m2} まで直す。
template <class Conv, class K>
void compose_inv_newton_step(const std::vector<K>& f, const std::vector<K>& df, int m, int m2, std::vector<K>& g) {
 std::vector<K> e= compose<Conv>(f, g, m2);  // f(g) - x
 e[1]-= K(1);
 const std::vector<K> h= compose<Conv>(df, g, m2);  // f'(g)
 const std::vector<K> ih= fps::inv<Conv>(h, m2);
 std::vector<K> q(m2 - m);
 convolve_range<Conv>(e.data(), m2, ih.data(), m2, m, m2, q.data());
 for (int i= m; i < m2; ++i) g[i]-= q[i - m];
}
}  // namespace compose_inv_internal

// f の合成の逆 g の先頭 n 項 (g[0] = 0)。f(0) = 0、f'(0) != 0。
template <class Conv= convolve_internal::Auto, class K>
std::vector<K> compose_inv_newton(const std::vector<K>& f, int n) {
 assert(n >= 1 && !f.empty() && f[0] == K());
 std::vector<K> g(n, K());
 if (n == 1) return g;
 assert(int(f.size()) >= 2 && f[1] != K());
 std::vector<K> df(f.size() - 1);
 for (int i= 0; i < int(df.size()); ++i) df[i]= f[i + 1] * K(i + 1);
 g[1]= f[1].inv();
 for (int m= 2; m < n;) {
  const int m2= std::min(2 * m, n);
  compose_inv_internal::compose_inv_newton_step<Conv, K>(f, df, m, m2, g);
  m= m2;
 }
 return g;
}
