#pragma once
#include <optional>
#include <vector>

#include "neo/base/core/nt/chinese_remainder.hpp"

// NeoLibrary の chinese_remainder で、法が互いに素とは限らない連立合同式を 1 本ずつ併合する。
// 法の最小公倍数が 2^64 未満なら解 x (0 <= x < lcm) が返る。本番のケースは lcm <= 10^18 で、
// 解が必ずある。解が無いときは std::nullopt を返す。
inline std::optional<unsigned long long> run(const std::vector<unsigned long long> &a,
                                             const std::vector<unsigned long long> &b) {
  const auto res = chinese_remainder(b.data(), a.data(), (int)a.size());
  if (!res) return std::nullopt;
  return res->first;
}
