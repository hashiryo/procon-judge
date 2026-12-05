#pragma once
// NeoLibrary の還元の道具 Plantard32 (1 <= M <= 2^32/phi の奇数 M の Plantard) をそのまま使う。
// 値は u32 のまま持ち、ハーネスが呼ぶ set/get を to/from に、mul/plus/pow をそのまま包む。
// 法が定数なら前計算が畳まれる。neo/base/core/nt/mod32.hpp が変わると測り直される。
#include "_shared/modulo-test/_common.hpp"
#include "neo/base/core/nt/mod32.hpp"
struct MP {
 Plantard32 md;
 constexpr MP(u32 m): md(m) {}
 u32 set(u32 n) const { return md.to(n); }
 u32 get(u32 v) const { return md.from(v); }
 u32 plus(u32 l, u32 r) const { return md.plus(l, r); }
 u32 mul(u32 l, u32 r) const { return md.mul(l, r); }
 u32 pow(u32 a, u64 e) const { return md.pow(a, e); }
};
