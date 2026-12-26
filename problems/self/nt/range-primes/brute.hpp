#pragma once
#include <vector>

// pj testdata crosscheck の愚直解。区間の数を 1 つずつ、2 から √x までのすべての整数で割る。
inline std::vector<unsigned long long> run(unsigned long long lo, unsigned long long hi) {
  std::vector<unsigned long long> res;
  for (unsigned long long x = lo < 2 ? 2 : lo; x <= hi; ++x) {
    bool prime = true;
    for (unsigned long long d = 2; d * d <= x && prime; ++d) prime = x % d != 0;
    if (prime) res.push_back(x);
  }
  return res;
}
