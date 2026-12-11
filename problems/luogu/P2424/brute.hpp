#pragma once
#include <vector>
// pj testdata crosscheck の愚直解。σ の篩を O(Y log Y) で作り、X から Y まで足す。
// seed 1000 以上が出す Y <= 10^5 の入力だけで使う。
inline unsigned long long run(unsigned long long x, unsigned long long y) {
  std::vector<unsigned long long> sigma(y + 1, 0);
  for (unsigned long long d = 1; d <= y; ++d)
    for (unsigned long long k = d; k <= y; k += d) sigma[k] += d;
  unsigned long long s = 0;
  for (unsigned long long i = x; i <= y; ++i) s += sigma[i];
  return s;
}
