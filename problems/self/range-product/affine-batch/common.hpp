#pragma once
// 提出が共有するもの。1 次関数 f(x) = a x + b の合成を値とするモノイドで、可換でも冪等でもない。
// 比べたいのは構造なので、積の書き方はここで揃える。a、b は 998244353 未満。
#include "pj.hpp"

constexpr u32 AFF_MOD = 998244353;

struct Aff {
  u32 a, b;
};

// x∘y (y を先に当ててから x を当てる)。
inline Aff aff_mul(const Aff &x, const Aff &y) {
  return {u32(u64(x.a) * y.a % AFF_MOD), u32((u64(x.a) * y.b + x.b) % AFF_MOD)};
}

struct AffMonoid {
  using T = Aff;
  static T ti() { return {1, 0}; }
  static T op(const T &x, const T &y) { return aff_mul(x, y); }
};
