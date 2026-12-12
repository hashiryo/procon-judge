#pragma once

#include "neo/base/core/nt/chinese_remainder.hpp"

// NeoLibrary の chinese_remainder で 3 本の合同式をまとめて解く。
// 法 P, Q, R はどの 2 つも互いに素なので、解 x は法 P Q R を法として 1 つに決まり、
// x <= N なら答えは floor((N - x) / (P Q R)) + 1。
inline unsigned long long run(unsigned long long n, unsigned long long p, unsigned long long q,
                              unsigned long long r, unsigned long long a, unsigned long long b,
                              unsigned long long c) {
  using u64 = unsigned long long;
  const u64 rs[3] = {a, b, c};
  const u64 ms[3] = {p, q, r};
  const auto res = chinese_remainder<u64>(rs, ms, 3);
  if (!res) return 0;  // 法は互いに素なので解は必ずある
  const auto [x, l] = *res;
  return x > n ? 0 : (n - x) / l + 1;
}
