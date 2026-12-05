#pragma once
// NeoLibrary の GF2p61m1 (法 2^61 - 1 の素体) をそのまま使う。2^61 ≡ 1 なので、積は 61 bit で 1 回折るだけで還元できる。
// neo/base/core/algebra/GF2p61m1.hpp が変わると測り直される。
#include "_shared/modulo-test/_common.hpp"
#include "neo/base/core/algebra/GF2p61m1.hpp"
struct MP {
 constexpr MP(u64) {}
 GF2p61m1 set(u64 n) const { return GF2p61m1(n); }
 u64 get(GF2p61m1 v) const { return v.val(); }
 GF2p61m1 plus(GF2p61m1 l, GF2p61m1 r) const { return l + r; }
 GF2p61m1 mul(GF2p61m1 l, GF2p61m1 r) const { return l * r; }
 GF2p61m1 pow(GF2p61m1 a, u64 e) const { return a.pow(e); }
};
