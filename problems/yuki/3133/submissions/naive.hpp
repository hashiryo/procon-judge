#pragma once
#include <optional>

// 比べ相手の素直な実装。N mod B と B の拡張 Euclid を、商と係数を交互に更新するループで解く。
// NeoLibrary の inv_gcd は Stein の方法 (引き算とシフト) で、こちらは割り算で進む。
inline std::optional<unsigned long long> run(unsigned long long n, unsigned long long b) {
  long long a = (long long)(n % b), m = (long long)b;
  long long old_r = a, r = m, old_s = 1, s = 0;
  while (r) {
    const long long q = old_r / r;
    const long long nr = old_r - q * r, ns = old_s - q * s;
    old_r = r, r = nr, old_s = s, s = ns;
  }
  if (old_r != 1) return std::nullopt;
  long long x = old_s % m;
  if (x < 0) x += m;
  return (unsigned long long)x;
}
