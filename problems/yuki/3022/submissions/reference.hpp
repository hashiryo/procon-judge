#pragma once
#include <array>
#include <vector>

// 比べ相手の参照実装 (ライブラリを読まない)。拡張 Euclid を割り算のループで解き、
// N k ≡ -M (mod 10^9) の最小の正整数解を出す。係数は 128 bit で持つ。
namespace yuki3022_reference {
using u64 = unsigned long long;
using i128 = __int128;

// a x + b y = g を満たす g を返し、x を返す。a, b >= 0、b >= 1。
inline u64 ext_gcd(u64 a, u64 b, i128 &x) {
  i128 old_r = a, r = b, old_s = 1, s = 0;
  while (r) {
    const i128 q = old_r / r;
    const i128 nr = old_r - q * r, ns = old_s - q * s;
    old_r = r, r = nr, old_s = s, s = ns;
  }
  x = old_s;
  return (u64)old_r;
}
}  // namespace yuki3022_reference

inline std::vector<long long> run(const std::vector<std::array<unsigned long long, 2>> &qs) {
  using namespace yuki3022_reference;
  constexpr u64 MOD = 1000000000ull;
  std::vector<long long> res;
  res.reserve(qs.size());
  for (const auto &q : qs) {
    const u64 r = q[0] % MOD;
    const u64 m = q[1] % MOD;
    const u64 t = m == 0 ? 0 : MOD - m;
    i128 x;
    const u64 g = ext_gcd(r, MOD, x);
    if (t % g) {
      res.push_back(-1);
      continue;
    }
    const u64 mq = MOD / g;
    i128 k = mq == 1 ? 0 : (i128)(t / g) * (x % (i128)mq) % (i128)mq;
    if (k < 0) k += mq;
    if (k == 0) k = mq;
    res.push_back((long long)k);
  }
  return res;
}
