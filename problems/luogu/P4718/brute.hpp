#pragma once
#include <vector>

// pj testdata crosscheck の愚直解。n を 2 から順に割って最大の素因数を出す。
// seed 1000 以上が出す、n <= 10^12 の小さい入力だけで使う。
inline std::vector<unsigned long long> run(const std::vector<unsigned long long>& ns) {
  std::vector<unsigned long long> r;
  r.reserve(ns.size());
  for (auto n : ns) {
    unsigned long long m = n, last = 0;
    for (unsigned long long d = 2; d * d <= m; ++d) {
      if (m % d) continue;
      last = d;
      while (m % d == 0) m /= d;
    }
    if (m > 1) last = m;
    r.push_back(last == n ? 0 : last);
  }
  return r;
}
