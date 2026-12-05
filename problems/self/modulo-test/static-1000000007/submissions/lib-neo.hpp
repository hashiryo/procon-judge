#pragma once
// NeoLibrary の ZMod<1000000007> をそのまま使い、使う側が書く形のまま演算子で計算する。
// neo/base/core/algebra/ZMod.hpp が変わると測り直される。
#include "_shared/modulo-test/_common.hpp"
#include "neo/base/core/algebra/ZMod.hpp"
struct MP {
 using Z= ZMod<1000000007>;
 constexpr MP(u32) {}
 Z set(u32 n) const { return Z(n); }
 u32 get(Z v) const { return v.val(); }
 Z plus(Z l, Z r) const { return l + r; }
 Z mul(Z l, Z r) const { return l * r; }
 Z pow(Z a, u64 e) const { return a.pow(e); }
};
