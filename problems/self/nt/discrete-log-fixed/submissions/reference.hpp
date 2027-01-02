#pragma once
// 参照実装 (ライブラリを読まない)。赤ちゃん歩みと大人歩み (baby-step giant-step)。表は法ごとに 1 回作る。
#include <cmath>
#include <cstdint>
#include <unordered_map>
#include <vector>
inline std::vector<long long> run(unsigned p, unsigned g, const std::vector<unsigned> &qs) {
  if (p <= 2) {
    std::vector<long long> ans(qs.size(), 0);
    return ans;
  }
  unsigned m = (unsigned)std::sqrt((double)(p - 1)) + 1;
  std::unordered_map<unsigned, unsigned> baby;
  baby.reserve((size_t)m * 2);
  unsigned long long cur = 1;
  for (unsigned j = 0; j < m; ++j) {
    baby.emplace((unsigned)cur, j);
    cur = cur * g % p;
  }
  // g^{-m} をフェルマーの小定理で作る。
  unsigned long long base = 1, x = g;
  for (unsigned e = m; e; e >>= 1, x = x * x % p)
    if (e & 1) base = base * x % p;
  unsigned long long inv = 1;
  x = base;
  for (unsigned e = p - 2; e; e >>= 1, x = x * x % p)
    if (e & 1) inv = inv * x % p;
  std::vector<long long> ans;
  ans.reserve(qs.size());
  for (unsigned a : qs) {
    unsigned long long gamma = a % p;
    long long res = -1;
    for (unsigned i = 0;; ++i) {
      auto it = baby.find((unsigned)gamma);
      if (it != baby.end()) {
        res = (long long)i * m + it->second;
        break;
      }
      gamma = gamma * inv % p;
    }
    ans.push_back(res);
  }
  return ans;
}
