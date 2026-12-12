#pragma once

#include "neo/base/core/nt/inv_gcd.hpp"

// NeoLibrary の inv_gcd で 3 本の合同式を 1 本ずつ併合する。
// chinese_remainder.hpp の chinese_remainder でもこの問題は解けるが、今のヘッダは
// 内部の補助関数 modulus を修飾なしで呼んでいて、pj のハーネス (using namespace std) の下では
// std::modulus と曖昧になって組めない。そこで、この提出は inv_gcd だけを使う。
inline unsigned long long run(unsigned long long n, unsigned long long p, unsigned long long q,
                              unsigned long long r, unsigned long long a, unsigned long long b,
                              unsigned long long c) {
  using u64 = unsigned long long;
  using u128 = unsigned __int128;
  u64 x = a % p, m = p;
  // x ≡ (今の値) (mod m) と x ≡ t (mod mo) を併合する。法は互いに素なので必ず解ける。
  auto merge = [&](u64 t, u64 mo) {
    const auto [g, inv] = inv_gcd(m, mo);  // m inv ≡ g (mod mo)、inv は m/g の逆元
    const u64 diff = (t + mo - x % mo) % mo;
    const u64 mq = mo / g;
    if (diff % g) return false;
    const u64 k = mq > 1 ? (u64)((u128)(diff / g) * inv % mq) : 0;
    x = (u64)((x + (u128)m * k) % ((u128)m * mq));
    m *= mq;
    return true;
  };
  if (!merge(b % q, q)) return 0;
  if (!merge(c % r, r)) return 0;
  if (x > n) return 0;
  return (n - x) / m + 1;
}
