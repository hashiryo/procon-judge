#pragma once
#include <cstdint>
#include "_shared/hashlazy/RollingHashLazy.hpp"
// 連結した列の多項式ハッシュのモノイド monoid::PolyHash61Lazy (仮名)。写し元は NeoLibrary の
// neo/base/ds/string/PolyHash61.hpp で、口は写し元と同じ。掛け算の最後の剰余を省き、op の中で足し算ごとに
// 1 回だけそろえる。値は前向きの h、後ろ向きの hr、基数の長さ乗 p を持ち、
// op((h1, hr1, p1), (h2, hr2, p2)) = (h1 p2 + h2, hr2 p1 + hr1, p1 p2)、ti() = (0, 0, 1)。
// 基数は RollingHashLazy::base() (プロセスごとの乱択の値) を使う。
// 値の上限: a, b < M のとき mul(a, b) <= 2M で、これに < M を足しても 3M 未満。mod は 0 <= x < 8M で
// [0, M) に戻るので、op の各成分は 1 回の折り返しと引き算でそろう。
namespace monoid {
struct PolyHash61Lazy {
 static constexpr std::uint64_t MOD= (std::uint64_t(1) << 61) - 1;
 struct T {
  std::uint64_t h, hr, p;
  bool operator==(const T& o) const { return h == o.h && hr == o.hr && p == o.p; }
 };
 static constexpr T ti() { return {0, 0, 1}; }
 [[gnu::always_inline]] static std::uint64_t mul(std::uint64_t a, std::uint64_t b) { return rolling_hash_lazy_internal::mod(rolling_hash_lazy_internal::mul(a, b)); }
 [[gnu::always_inline]] static std::uint64_t mul_lazy(std::uint64_t a, std::uint64_t b) { return rolling_hash_lazy_internal::mul(a, b); }
 [[gnu::always_inline]] static std::uint64_t mod(std::uint64_t x) { return rolling_hash_lazy_internal::mod(x); }
 [[gnu::always_inline]] static std::uint64_t add(std::uint64_t a, std::uint64_t b) { return rolling_hash_lazy_internal::mod(a + b); }
 [[gnu::always_inline]] static std::uint64_t sub(std::uint64_t a, std::uint64_t b) { return a >= b ? a - b : a + MOD - b; }
 [[gnu::always_inline]] static T op(T a, T b) {
  return {rolling_hash_lazy_internal::mod(rolling_hash_lazy_internal::mul(a.h, b.p) + b.h),
          rolling_hash_lazy_internal::mod(rolling_hash_lazy_internal::mul(b.hr, a.p) + a.hr),
          rolling_hash_lazy_internal::mod(rolling_hash_lazy_internal::mul(a.p, b.p))};
 }
 // 1 項だけの値。ハッシュは v を法で割った余り、後ろ向きも同じ、基数の長さ乗は基数。
 [[gnu::always_inline]] static T single(std::uint64_t v) {
  const std::uint64_t x= v % MOD;
  return {x, x, RollingHashLazy::base()};
 }
 [[gnu::always_inline]] static T from_char(char c) { return single(std::uint64_t((unsigned char)c)); }
};
}
