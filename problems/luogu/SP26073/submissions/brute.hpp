#pragma once
#include <vector>
// pj testdata crosscheck の愚直解。D(n) = Σ_{k<=n} ⌊n/k⌋ をそのまま足す O(n)。
// seed 1000 以上が出す N <= 10^6 の入力だけで使う。
inline unsigned __int128 sp26073_divsum_brute(unsigned long long n) {
  unsigned __int128 s = 0;
  for (unsigned long long k = 1; k <= n; ++k) s += n / k;
  return s;
}
inline std::vector<unsigned __int128> run(const std::vector<unsigned long long> &ns) {
  std::vector<unsigned __int128> r(ns.size());
  for (std::size_t i = 0; i < ns.size(); ++i) r[i] = sp26073_divsum_brute(ns[i]);
  return r;
}
