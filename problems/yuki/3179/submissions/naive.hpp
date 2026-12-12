#pragma once

#include <utility>

// 比べ相手の素直な実装。合同式を 1 本ずつ併合する (拡張 Euclid で 2 本ずつ解く)。
// NeoLibrary の chinese_remainder は 3 本を同時に Garner の形で解く。
namespace yuki_3179_naive_internal {
using u64 = unsigned long long;
using i64 = long long;
using i128 = __int128;

inline u64 gcd_u64(u64 a, u64 b) {
  while (b) {
    const u64 t = a % b;
    a = b, b = t;
  }
  return a;
}

// a x ≡ g (mod b) の g と、0 <= x < b / g の x を返す。b >= 1。
inline std::pair<u64, u64> ext_gcd(u64 a, u64 b) {
  i64 old_r = (i64)a, r = (i64)b, old_s = 1, s = 0;
  while (r) {
    const i64 q = old_r / r;
    const i64 nr = old_r - q * r, ns = old_s - q * s;
    old_r = r, r = nr, old_s = s, s = ns;
  }
  const u64 g = (u64)(old_r < 0 ? -old_r : old_r);
  const i64 m = (i64)(b / g);
  i64 x = old_s % m;
  if (x < 0) x += m;
  return {g, (u64)x};
}
}  // namespace yuki_3179_naive_internal

inline unsigned long long run(unsigned long long n, unsigned long long p, unsigned long long q,
                              unsigned long long r, unsigned long long a, unsigned long long b,
                              unsigned long long c) {
  using namespace yuki_3179_naive_internal;
  u64 x = a % p, m = p;
  // x ≡ (今の値) (mod m) と x ≡ t (mod mo) を併合する。
  auto merge = [&](u64 t, u64 mo) {
    const u64 g = gcd_u64(m, mo);
    const u64 diff = (t + mo - x % mo) % mo;
    const u64 mq = mo / g;
    if (diff % g) return false;
    const auto [gg, inv] = ext_gcd((m / g) % mq, mq);
    (void)gg;
    const u64 k = (u64)((i128)(diff / g) * inv % mq);
    x = (u64)((x + (i128)m * k) % ((i128)m * mq));
    m *= mq;
    return true;
  };
  if (!merge(b % q, q)) return 0;
  if (!merge(c % r, r)) return 0;
  if (x > n) return 0;
  return (n - x) / m + 1;
}
