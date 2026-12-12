#pragma once
// オイラーの判定法で平方剰余かを調べる。NeoLibrary を読まない比べ相手。
// K = (P - 1) / 2 として (2n + 3)^2 ≡ 9 - 4(K^2 + 4K + 2) (mod P) に解があるか、
// すなわち右辺が 0 か、右辺^((P-1)/2) ≡ 1 (mod P) かを見る。
namespace yuki2191_ref {
using u64 = unsigned long long;
using u128 = unsigned __int128;
inline u64 pow_mod(u64 a, u64 e, u64 m) {
  u64 r = 1 % m;
  for (a %= m; e; e >>= 1) {
    if (e & 1) r = (u64)(u128(r) * a % m);
    a = (u64)(u128(a) * a % m);
  }
  return r;
}
}  // namespace yuki2191_ref

inline bool run(unsigned long long p) {
  using namespace yuki2191_ref;
  const u64 k = (p - 1) / 2;
  const u64 t = (u64)((u128)k * k % p);
  const u64 u = (t + 4 * k % p + 2) % p;
  const u64 rhs = (9 + p - 4 * u % p) % p;
  if (rhs == 0) return true;
  return pow_mod(rhs, (p - 1) / 2, p) == 1;
}
