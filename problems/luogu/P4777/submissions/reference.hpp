#pragma once
#include <optional>
#include <vector>

// 期待出力を作る参照実装 (ライブラリを読まない)。合同式を 1 本ずつ併合する素直な CRT。
// x ≡ r (mod m) を x (0 <= x < lcm) と lcm で持ち、次を足すたびに
//   g = gcd(lcm, m) を取り、r - x が g で割れなければ解なし、
//   t = ((r - x) / g) * (lcm / g)^{-1} mod (m / g)、x += lcm * t、lcm *= m / g
// で更新する。逆元は拡張 Euclid。積は 128 bit で持つ。
namespace luogu_p4777_reference {
using u64 = unsigned long long;
using u128 = unsigned __int128;

inline u64 gcd_u64(u64 a, u64 b) {
  while (b) {
    const u64 t = a % b;
    a = b, b = t;
  }
  return a;
}

// a x + b y = g を満たす g を返し、x を係数として返す。a, b は 2^62 未満、b >= 1。
inline u64 ext_gcd(u64 a, u64 b, long long &x) {
  long long old_r = (long long)a, r = (long long)b, old_s = 1, s = 0;
  while (r) {
    const long long q = old_r / r;
    const long long nr = old_r - q * r, ns = old_s - q * s;
    old_r = r, r = nr, old_s = s, s = ns;
  }
  x = old_s;
  return (u64)old_r;
}
}  // namespace luogu_p4777_reference

inline std::optional<unsigned long long> run(const std::vector<unsigned long long> &a,
                                             const std::vector<unsigned long long> &b) {
  using namespace luogu_p4777_reference;
  u64 x = 0, len = 1;
  for (std::size_t i = 0; i < a.size(); ++i) {
    const u64 mi = a[i];
    const u64 ri = b[i] % mi;
    const u64 g = gcd_u64(len, mi);
    const u64 xr = x % mi;
    const u64 diff = ri >= xr ? ri - xr : mi - (xr - ri);
    if (diff % g) return std::nullopt;
    const u64 mq = mi / g;
    u64 t = 0;
    if (mq > 1) {
      long long inv;
      const u64 gg = ext_gcd((len / g) % mq, mq, inv);
      (void)gg;
      long long iv = inv % (long long)mq;
      if (iv < 0) iv += (long long)mq;
      t = (u64)((u128)(diff / g % mq) * (u64)iv % mq);
    }
    x = (u64)((u128)x + (u128)len * t);
    len *= mq;
  }
  return x;
}
