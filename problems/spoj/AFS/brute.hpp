#pragma once
#include <vector>
// pj testdata crosscheck の愚直解。Σσ(N) = Σ_{d=1}^{N} d⌊N/d⌋ をそのまま足す O(N)。
// seed 1000 以上が出す N <= 10^5 の入力だけで使う。
inline std::vector<unsigned long long> run(const std::vector<unsigned long long> &ns) {
  std::vector<unsigned long long> r(ns.size());
  for (std::size_t i = 0; i < ns.size(); ++i) {
    const unsigned long long n = ns[i];
    unsigned __int128 s = 0;
    for (unsigned long long d = 1; d <= n; ++d) s += (unsigned __int128)d * (n / d);
    r[i] = (unsigned long long)(s - (unsigned __int128)n * (n + 1) / 2);
  }
  return r;
}
