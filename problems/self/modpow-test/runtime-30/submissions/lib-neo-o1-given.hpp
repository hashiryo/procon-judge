#pragma once
#include "_shared/modulo-test/_common.hpp"
// NeoLibrary の FareyPow に原始根を渡す形を使う。法 p は入力で与えられ、前計算 (Farey の表、log の表、
// g^x の 2 段の表) は構築子の中で行う。ハーネスは構築子を計測区間の中で作るので、前計算も計測に入る。
// 原始根を渡すと、構築子の中の p - 1 の試し割りと原始根の探索が省ける。表に無い法は内部で求める形に回す。
// neo/base/core/nt/farey_mod.hpp が変わると測り直される。
#include "neo/base/core/nt/farey_mod.hpp"
// gen.py が使う 30 bit の素数と原始根の組 (手元で farey_mod_internal::primitive_root を呼んで作った)。
static unsigned primitive_root_of(unsigned p) {
 switch(p) {
  case 998244353u: return 3;
  case 1000000007u: return 5;
  case 1000000009u: return 13;
  case 924844033u: return 5;
  case 985661441u: return 3;
  case 754974721u: return 11;
  case 167772161u: return 3;
 }
 return 0;
}
// 法 p は入力 (素数)。g = 0 は「原始根を渡さない」の意味。
static FareyPow farey_pow_of(unsigned p) {
 const unsigned g= primitive_root_of(p);
 return g ? FareyPow(p, g) : FareyPow(p);
}
struct MP {
 u32 mod;
 FareyPow fp;
 explicit MP(u32 m): mod(m), fp(farey_pow_of(m)) {}
 inline u32 set(u32 n) const { return n < mod ? n : n % mod; }
 inline u32 get(u32 n) const { return n; }
 inline u32 norm(u32 n) const { return n; }
 inline u32 mul(u32 l, u32 r) const { return u32(u64(l) * r % mod); }
 inline u32 plus(u32 l, u32 r) const { return l+= r, l < mod ? l : l - mod; }
 inline u32 diff(u32 l, u32 r) const { return l-= r, l >> 31 ? l + mod : l; }
 inline u32 pow(u32 a, u64 e) const { return fp.pow(a, e); }
};
