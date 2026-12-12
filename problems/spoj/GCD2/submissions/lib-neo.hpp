#pragma once
#include <string>
#include <vector>

#include "neo/base/core/nt/BigInt.hpp"

// NeoLibrary の BigInt で B (250 桁まで) を読み、B % A の余りを出してから gcd を取る。
// A = 0 のときは gcd(0, B) = B をそのまま返す。
namespace spoj_gcd2_neo_internal {
using u64 = unsigned long long;

inline u64 gcd_u64(u64 a, u64 b) {
  while (b) {
    const u64 t = a % b;
    a = b, b = t;
  }
  return a;
}

inline std::string trim_leading_zeros(const std::string &s) {
  std::size_t p = 0;
  while (p + 1 < s.size() && s[p] == '0') ++p;
  return s.substr(p);
}
}  // namespace spoj_gcd2_neo_internal

inline std::vector<std::string> run(const std::vector<unsigned long long> &as,
                                    const std::vector<std::string> &bs) {
  using namespace spoj_gcd2_neo_internal;
  std::vector<std::string> res;
  res.reserve(as.size());
  for (std::size_t i = 0; i < as.size(); ++i) {
    const u64 a = as[i];
    if (a == 0) {
      res.push_back(trim_leading_zeros(bs[i]));
      continue;
    }
    const BigInt b = BigInt::read(bs[i]);
    const u64 r = std::stoull((b % BigInt(a)).to_string());
    res.push_back(std::to_string(gcd_u64(a, r)));
  }
  return res;
}
