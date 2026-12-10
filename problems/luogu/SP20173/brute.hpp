#pragma once
#include <vector>

// pj testdata crosscheck の愚直解。d(i²) を最小素因数で素因数分解して作り、Σ_{i≤n} を出す。
// O(n log n)。seed 1000 以上の小さい n (≤ 10^6) だけで使う。
inline unsigned long long sp20173_brute(unsigned long long n) {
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
      d *= 2ull * e + 1;
    }
    s += d;
  }
  return s;
}

inline std::vector<unsigned long long> run(const std::vector<unsigned long long> &ns) {
  std::vector<unsigned long long> r(ns.size());
  for (std::size_t i = 0; i < ns.size(); ++i) r[i] = sp20173_brute(ns[i]);
  return r;
}
