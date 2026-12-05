#pragma once
// 法 10^9 + 7 は 2^30 未満なので ZMod<1000000007> でも持てる。こちらは、同じ鎖を還元の道具 Montgomery64 で持った版で、
// ZMod (Barrett) と Montgomery の鎖の速さを同じ束で比べるために並べる。
// neo/base/core/nt/mod64.hpp が変わると測り直される。
#include "_shared/modulo-test/_common.hpp"
#include "neo/base/core/nt/mod64.hpp"
struct MP {
 Montgomery64 md;
 constexpr MP(u32 m): md(m) {}
 u64 set(u64 n) const { return md.to(n); }
 u64 get(u64 v) const { return md.from(v); }
 u64 plus(u64 l, u64 r) const { return md.plus(l, r); }
 u64 mul(u64 l, u64 r) const { return md.mul(l, r); }
 u64 pow(u64 a, u64 e) const { return md.pow(a, e); }
};
