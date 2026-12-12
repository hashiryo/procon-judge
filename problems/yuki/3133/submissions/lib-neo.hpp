#pragma once
#include <optional>

#include "neo/base/core/nt/inv_gcd.hpp"

// NeoLibrary の inv_gcd を使う。N mod B と B の gcd が 1 のときだけ解があり、
// その逆元が最小の非負整数 i になる。B = 1 のときは inv_gcd(0, 1) が (1, 0) を返す。
inline std::optional<unsigned long long> run(unsigned long long n, unsigned long long b) {
  const unsigned long long r = n % b;
  const auto [g, x] = inv_gcd(r, b);
  if (g != 1) return std::nullopt;
  return x;
}
