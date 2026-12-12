#pragma once
#include <vector>
// 試し割りで素因数を重複込みで昇順に返す。NeoLibrary を読まない比べ相手。
inline std::vector<unsigned long long> run(unsigned long long n) {
  std::vector<unsigned long long> out;
  while (n % 2 == 0) out.push_back(2), n /= 2;
  for (unsigned long long d = 3; d * d <= n; d += 2)
    while (n % d == 0) out.push_back(d), n /= d;
  if (n > 1) out.push_back(n);
  return out;
}
