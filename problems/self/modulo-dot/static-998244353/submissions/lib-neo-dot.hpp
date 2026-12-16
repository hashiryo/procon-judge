#pragma once
// NeoLibrary の ZMod<998244353> (法が定数) をそのまま使う。口は lib-neo.hpp と同じで、内積 dot だけを
// neo/base/core/algebra/dot.hpp の dot で計算する。dot は入口で値を M 未満に直してから、積を 16 個ずつ
// u64 にためて 1 回だけ還元する。lib-neo.hpp の dot は 1 積ずつ演算子で還元する (ZMod.hpp の演算子)。
// neo/base/core/algebra/ZMod.hpp と dot.hpp が変わると測り直される。
#include "_shared/modulo-test/_common.hpp"
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/algebra/dot.hpp"
struct MP {
 using Z= ZMod<998244353>;
 constexpr MP(u32) {}
 Z set(u32 n) const { return Z(n); }
 u32 get(Z v) const { return v.val(); }
 Z plus(Z l, Z r) const { return l + r; }
 Z mul(Z l, Z r) const { return l * r; }
 Z pow(Z a, u64 e) const { return a.pow(e); }
 typename Z::Fixed fix(Z w) const { return w.fixed(); }
 Z mul_fix(Z a, typename Z::Fixed w) const { return a * w; }
 Z from_i64(long long a) const { return Z(a); }
 Z dot(const Z* a, const Z* b, size_t n) const { return ::dot(a, b, n); }
};
