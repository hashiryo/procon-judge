#pragma once
// 愚直解。f の項を高い次数から Horner 法で足し、多項式の掛け算は係数の組を全部回る。N が数百くらいまで。
#include <vector>
inline std::vector<unsigned> solve(const std::vector<int>& dim, const std::vector<unsigned>& f, const std::vector<unsigned>& g) {
  const unsigned long long P = 998244353;
  const int n = int(g.size());
  const auto mul = [&](const std::vector<unsigned>& a, const std::vector<unsigned>& b) {
    std::vector<unsigned> c(n);
    for (int i = 0; i < n; ++i) {
      for (int j = 0; j < n; ++j) {
        int x = i, y = j, p = 1, r = 0;
        bool ok = true;
        for (int d : dim) {
          const int s = x % d + y % d;
          if (s >= d) {
            ok = false;
            break;
          }
          r += s * p, p *= d, x /= d, y /= d;
        }
        if (ok) c[r] = (c[r] + (unsigned long long)a[i] * b[j]) % P;
      }
    }
    return c;
  };
  std::vector<unsigned> h(n);
  for (int j = int(f.size()); j--;) {
    h = mul(h, g);
    h[0] = (h[0] + (unsigned long long)f[j]) % P;
  }
  return h;
}
