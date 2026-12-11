#pragma once
#include <algorithm>
#include <vector>
// 期待出力を作る参照実装。N < 10^6 なので、σ (約数の和) を約数ごとに足す篩で作り、
// s1(k) = σ(k) - k の累積和を出す。O(M log M)、M = max N。
inline std::vector<unsigned long long> run(const std::vector<unsigned long long> &ns) {
  unsigned long long m = 0;
  for (auto n : ns) m = std::max(m, n);
  std::vector<unsigned long long> sigma(m + 1, 0);
  for (unsigned long long d = 1; d <= m; ++d)
    for (unsigned long long k = d; k <= m; k += d) sigma[k] += d;
  std::vector<unsigned long long> a(m + 1, 0);
  for (unsigned long long k = 1; k <= m; ++k) a[k] = a[k - 1] + (sigma[k] - k);
  std::vector<unsigned long long> r(ns.size());
  for (std::size_t i = 0; i < ns.size(); ++i) r[i] = a[ns[i]];
  return r;
}
