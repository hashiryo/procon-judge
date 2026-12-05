#pragma once
#include "_shared/modulo-test/_common.hpp"
// NeoLibrary の FareyPow を使う。法 p を固定して原始根を求め、log の表と g^x の 2 段の表を作って
// a^e = g^{e log a} を O(1) で引く (maspy の 1 問 O(1) の方法)。前計算は構築子の中で行い、
// ハーネスは構築子を計測区間の中で作るので、前計算も計測に入る。
// neo/base/core/nt/farey_mod.hpp が変わると測り直される。
#include "neo/base/core/nt/farey_mod.hpp"
struct MP {
 u32 mod;
 FareyPow fp;
 explicit MP(u32 m): mod(m), fp(m) {}
 inline u32 set(u32 n) const { return n < mod ? n : n % mod; }
 inline u32 get(u32 n) const { return n; }
 inline u32 norm(u32 n) const { return n; }
 inline u32 mul(u32 l, u32 r) const { return u32(u64(l) * r % mod); }
 inline u32 plus(u32 l, u32 r) const { return l+= r, l < mod ? l : l - mod; }
 inline u32 diff(u32 l, u32 r) const { return l-= r, l >> 31 ? l + mod : l; }
 inline u32 pow(u32 a, u64 e) const { return fp.pow(a, e); }
};
