#pragma once
#include <algorithm>
#include <vector>
// pj testdata crosscheck の愚直解。σ の篩を O(M log M) で作り (M = max n)、
// s1(k) = σ(k) - k の累積和を出す。seed 1000 以上が出す n <= 10^5 の入力だけで使う。
inline std::vector<unsigned __int128> run(const std::vector<unsigned long long> &ns) {
  unsigned long long m = 0;
  for (auto n : ns) m = std::max(m, n);
  std::vector<unsigned long long> sigma(m + 1, 0);
  for (unsigned long long d = 1; d <= m; ++d)
    for (unsigned long long k = d; k <= m; k += d) sigma[k] += d;
  std::vector<unsigned long long> a(m + 1, 0);
  for (unsigned long long k = 1; k <= m; ++k) a[k] = a[k - 1] + (sigma[k] - k);
  std::vector<unsigned __int128> r(ns.size());
  for (std::size_t i = 0; i < ns.size(); ++i) r[i] = a[ns[i]];
  return r;
}
