#pragma once
#include <vector>

// pj testdata crosscheck の愚直解。d(i^k) = Π(k·a_j + 1) (mod 2^64) を最小素因数で作り、Σ_{i≤n} を出す。
// O(n log n)。seed 1000 以上の小さい n (≤ 10^6) だけで使う。k は大きくてもよい。
inline unsigned long long sp34096_brute(unsigned long long n, unsigned long long k) {
  if (n == 0) return 0;
  const unsigned N = (unsigned)n;
  std::vector<unsigned> spf(N + 1, 0);
  for (unsigned i = 2; (unsigned long long)i * i <= N; ++i)
    if (!spf[i])
      for (unsigned long long j = (unsigned long long)i * i; j <= N; j += i)
        if (!spf[j]) spf[j] = i;
  unsigned long long s = 0;
  for (unsigned i = 1; i <= N; ++i) {
    unsigned long long m = i, d = 1;
    while (m > 1) {
      const unsigned p = spf[m] ? spf[m] : (unsigned)m;
      unsigned e = 0;
      while (m % p == 0) m /= p, ++e;
      d *= k * (unsigned long long)e + 1;
    }
    s += d;
  }
  return s;
}

inline std::vector<unsigned long long> run(const std::vector<unsigned long long> &ns,
                                           const std::vector<unsigned long long> &ks) {
  std::vector<unsigned long long> r(ns.size());
  for (std::size_t i = 0; i < ns.size(); ++i) r[i] = sp34096_brute(ns[i], ks[i]);
  return r;
}
