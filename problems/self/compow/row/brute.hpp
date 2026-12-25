#pragma once
// 愚直解: 合成を Horner 法の O(n^3) で行い、k 回の合成を 2 進展開でまとめる (crosscheck 用)。
// ライブラリも intrinsics も使わない。小さい入力 (n <= 20 ほど) だけを想定している。
#include <vector>
namespace compow_brute {
constexpr unsigned long long MOD = 998244353;
// f(g) mod x^n。g[0] = 0 であること。g^m は m 次から始まるので、p = g^m の掛け算は次数 m 以上の所だけを持つ。
inline std::vector<unsigned> compose_naive(const std::vector<unsigned>& f, const std::vector<unsigned>& g, int n) {
  std::vector<unsigned> acc(n, 0), p(n, 0);
  p[0] = 1;
  for (int k = 0; k < n; ++k) {
    const unsigned c = k < int(f.size()) ? f[k] : 0;
    if (c)
      for (int i = 0; i < n; ++i)
        if (p[i]) acc[i] = unsigned((acc[i] + (unsigned long long)c * p[i]) % MOD);
    if (k + 1 < n) {
      std::vector<unsigned> q(n, 0);
      for (int i = k; i < n; ++i)
        if (p[i])
          for (int j = 1; i + j < n; ++j)
            if (g[j]) q[i + j] = unsigned((q[i + j] + (unsigned long long)p[i] * g[j]) % MOD);
      p.swap(q);
    }
  }
  return acc;
}
}  // namespace compow_brute
inline std::vector<unsigned> run(int n, unsigned long long k, const std::vector<unsigned>& f) {
  std::vector<unsigned> base(n, 0), res(n, 0);
  for (int i = 0; i < n && i < int(f.size()); ++i) base[i] = f[i] % compow_brute::MOD;
  if (n >= 2) res[1] = 1;
  while (k) {
    if (k & 1) res = compow_brute::compose_naive(base, res, n);
    k >>= 1;
    if (k) base = compow_brute::compose_naive(base, base, n);
  }
  return res;
}
