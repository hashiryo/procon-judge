#pragma once
// NeoLibrary の還元の道具 Div2By164 (2^64 未満の任意の法の div2by1) をそのまま使う。値は u64 のまま持ち、
// ハーネスが呼ぶ set/get を to/from に、mul/plus/pow をそのまま包む。法が定数なら前計算が畳まれる。
// neo/base/core/nt/mod64.hpp が変わると測り直される。
#include "_shared/modulo-test/_common.hpp"
#include "neo/base/core/nt/mod64.hpp"
struct MP {
 Div2By164 md;
 constexpr MP(u64 m): md(m) {}
 u64 set(u64 n) const { return md.to(n); }
 u64 get(u64 v) const { return md.from(v); }
 u64 plus(u64 l, u64 r) const { return md.plus(l, r); }
 u64 mul(u64 l, u64 r) const { return md.mul(l, r); }
 u64 pow(u64 a, u64 e) const { return md.pow(a, e); }
};
