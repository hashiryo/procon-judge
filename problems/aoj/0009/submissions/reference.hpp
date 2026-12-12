#pragma once
#include <vector>
// エラトステネスの篩で π(n) の表を n の最大まで作り、各 n を引く。
// NeoLibrary を読まない比べ相手。
inline std::vector<unsigned long long> run(const std::vector<unsigned long long>& ns) {
  unsigned mx = 0;
  for (unsigned long long n : ns)
    if ((unsigned)n > mx) mx = (unsigned)n;
  std::vector<unsigned char> comp(mx + 1, 0);
  std::vector<unsigned long long> pi(mx + 1, 0);
  for (unsigned i = 2; i <= mx; ++i) {
    if (!comp[i])
      for (unsigned long long j = (unsigned long long)i * i; j <= mx; j += i) comp[(size_t)j] = 1;
    pi[i] = pi[i - 1] + (comp[i] ? 0 : 1);
  }
  std::vector<unsigned long long> out;
  out.reserve(ns.size());
  for (unsigned long long n : ns) out.push_back(pi[(size_t)n]);
  return out;
}
