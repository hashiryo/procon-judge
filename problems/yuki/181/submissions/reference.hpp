#pragma once
#include <utility>

// 比べ相手の参照実装。ライブラリは読まない。
// 指数を φ の鎖でたどる。再帰の値が「真の値そのもの」(法より小さいと分かっている) ときは
// そのまま指数に使い、そうでなければ φ(m) を足す (指数が log2(m) 以上のとき、
// a^(e + φ(m)) ≡ a^e (mod m))。真の値が法以上だと分かっているときは、指数も法以上なので
// この置き換えが使える。
namespace yuki181_ref {
using u64 = unsigned long long;
using u128 = unsigned __int128;

inline u64 phi(u64 n) {
  u64 r = n;
  for (u64 p = 2; p * p <= n; ++p) {
    if (n % p) continue;
    while (n % p == 0) n /= p;
    r -= r / p;
  }
  if (n > 1) r -= r / n;
  return r;
}

inline u64 pow_mod(u64 a, u64 e, u64 m) {
  u64 r = 1 % m;
  for (a %= m; e; e >>= 1) {
    if (e & 1) r = (u64)(u128(r) * a % m);
    a = (u64)(u128(a) * a % m);
  }
  return r;
}

// a^r を法 m で。a^r が m 未満なら exact を true にする (そのとき値は真の値そのもの)。
inline std::pair<u64, bool> pow_small(u64 a, u64 r, u64 m) {
  const u64 v = pow_mod(a, r, m);
  u128 x = 1;
  bool exact = true;
  for (u64 i = 0; i < r; ++i) {
    x *= a;
    if (x >= m) {
      exact = false;
      break;
    }
  }
  return {v, exact};
}

// A↑↑N mod m と、その値が真の値そのもの (m 未満) かどうか。
inline std::pair<u64, bool> tower(u64 a, u64 n, u64 m) {
  // 法 1 では値は 0 だが、真の値は 0 とは限らない。exact は false にする。
  if (m == 1) return {0, false};
  if (n == 0) return {1 % m, true};
  if (n == 1) return {a % m, a < m};
  const u64 ph = phi(m);
  const auto r = tower(a, n - 1, ph);
  if (r.second) return pow_small(a, r.first, m);
  return {pow_mod(a, r.first + ph, m), false};
}
}  // namespace yuki181_ref

inline unsigned long long run(unsigned long long a, unsigned long long n, unsigned long long m) {
  return yuki181_ref::tower(a, n, m).first;
}
