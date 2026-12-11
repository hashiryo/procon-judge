#pragma once
#include <cstdint>
#include "_shared/hashlazy/RollingHashGf2.hpp"
// 連結した列の多項式ハッシュのモノイド monoid::PolyHash61Gf2 (仮名)。写し元は NeoLibrary の
// neo/base/ds/string/PolyHash61.hpp で、口は写し元と同じ。体は GF(2^64) で、掛け算は
// gf2p64_internal::mul、足し算と引き算は XOR。値は前向きの h、後ろ向きの hr、基数の長さ乗 p を持ち、
// op((h1, hr1, p1), (h2, hr2, p2)) = (h1 p2 + h2, hr2 p1 + hr1, p1 p2)、ti() = (0, 0, 1)。
// 基数は RollingHashGf2::base() (プロセスごとの乱択の 0 でない元) を使う。
// MOD は写し元の口に合わせて残した値で、この版の法ではない (法は体 GF(2^64) で、剰余は取らない)。
namespace monoid {
struct PolyHash61Gf2 {
 static constexpr std::uint64_t MOD= (std::uint64_t(1) << 61) - 1;
 struct T {
  std::uint64_t h, hr, p;
  bool operator==(const T& o) const { return h == o.h && hr == o.hr && p == o.p; }
 };
 static constexpr T ti() { return {0, 0, 1}; }
 [[gnu::always_inline]] static std::uint64_t mul(std::uint64_t a, std::uint64_t b) { return gf2p64_internal::mul(a, b); }
 [[gnu::always_inline]] static std::uint64_t add(std::uint64_t a, std::uint64_t b) { return a ^ b; }
 [[gnu::always_inline]] static std::uint64_t sub(std::uint64_t a, std::uint64_t b) { return a ^ b; }
 [[gnu::always_inline]] static T op(T a, T b) { return {gf2p64_internal::mul(a.h, b.p) ^ b.h, gf2p64_internal::mul(b.hr, a.p) ^ a.hr, gf2p64_internal::mul(a.p, b.p)}; }
 // 1 項だけの値。ハッシュは値そのもの (体の元)、後ろ向きも同じ、基数の長さ乗は基数。
 [[gnu::always_inline]] static T single(std::uint64_t v) { return {v, v, RollingHashGf2::base()}; }
 [[gnu::always_inline]] static T from_char(char c) { return single(std::uint64_t((unsigned char)c)); }
};
}
