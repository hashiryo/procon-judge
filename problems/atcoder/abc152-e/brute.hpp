#pragma once
#include <vector>

// pj testdata crosscheck の愚直解。lcm を 128 bit で 1 つずつ併合してそのまま作り、
// Σ lcm / A_i も 128 bit で足して最後に 10^9+7 で割った余りを返す。
// 小さい種 (seed 1000 以上、N <= 6、A_i <= 100) だけで使う。
namespace atcoder_abc152_e_brute {
using u128 = unsigned __int128;

inline u128 gcd128(u128 a, u128 b) {
  while (b) {
    const u128 t = a % b;
    a = b, b = t;
  }
  return a;
}
}  // namespace atcoder_abc152_e_brute

inline long long run(const std::vector<unsigned long long>& a) {
  using namespace atcoder_abc152_e_brute;
  u128 lcm = 1;
  for (unsigned long long x : a) lcm = lcm / gcd128(lcm, x) * x;
  u128 sum = 0;
  for (unsigned long long x : a) sum += lcm / x;
  return (long long)(sum % 1000000007);
}
