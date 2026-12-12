#pragma once
#include <utility>
// a x + b y = gcd(a, b) の整数解のうち |x| + |y| が最小のものを返す。同じ最小が複数あれば x <= y。
// 最小ノルムの解は NeoLibrary の inv_gcd_min が返す。
#include "neo/base/core/nt/inv_gcd.hpp"

inline std::pair<long long, long long> run(unsigned long long a, unsigned long long b) {
  return inv_gcd_min<long long>((long long)a, (long long)b);  // a, b <= 10^9
}
