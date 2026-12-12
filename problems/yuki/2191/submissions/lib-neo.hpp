#pragma once
// K = (P - 1) / 2。n^2 + 3n + K^2 + 4K + 2 ≡ 0 (mod P) は、両辺を 4 倍して平方完成すると
// (2n + 3)^2 ≡ 9 - 4(K^2 + 4K + 2) (mod P) になる。2 は P (奇素数) で可逆なので、
// 右辺が平方剰余かどうかと解の有無は一致する。NeoLibrary の sqrt_mod で確かめる。
#include "neo/base/core/nt/sqrt_mod.hpp"

inline bool run(unsigned long long p) {
  using u64 = unsigned long long;
  using u128 = unsigned __int128;
  const u64 k = (p - 1) / 2;
  const u64 t = (u64)((u128)k * k % p);       // K^2 mod P
  const u64 u = (t + 4 * k % p + 2) % p;      // K^2 + 4K + 2 mod P
  const u64 rhs = (9 + p - 4 * u % p) % p;    // 9 - 4(K^2 + 4K + 2) mod P
  return sqrt_mod(rhs, p) >= 0;
}
