#pragma once
#include "neo/algo/compute/nt/kth_root.hpp"

// 2 実解の間の整数の個数は ceil(β) - floor(α) - 1。α、β は
// (-B ∓ √D) / (2A) (D = B^2 - 4AC) で、A < 0 のときは係数ごと符号を変えて A > 0 にする。
// 平方根の整数部は kth_root(D, 2) で出し、floor((x + y√D) / z) は √D の整数部から
// 1 だけ直して出す (y は ±1、z = 2A > 0 なので、floor の候補は 2 つだけ)。
namespace yuki3361_neolib {
using i64 = long long;
using i128 = __int128;

// y√D >= c か。y は -1、0、1 のどれか。
inline bool ge_y_sqrt(i128 y, i128 c, i128 D) {
  if (y == 0) return 0 >= c;
  if (y > 0) {
    if (c < 0) return true;
    return y * y * D >= c * c;
  }
  if (c >= 0) return false;
  return y * y * D <= c * c;
}

// floor((x + y√D) / z)、z > 0。
inline i64 floor_div_sqrt(i128 x, i128 y, i128 D, i128 z) {
  const i64 r = (i64)kth_root((unsigned long long)D, 2);
  const i128 num = x + y * (i128)r;
  i64 q = (i64)(num / z);
  if (num % z != 0 && num < 0) --q;  // 負のときは床の側へ 1 だけ下げる
  if (y == 0) return q;
  if (y > 0) {
    const i128 c = z * (i128)(q + 1) - x;
    return q + (ge_y_sqrt(y, c, D) ? 1 : 0);
  }
  const i128 c = z * (i128)q - x;
  return q - (ge_y_sqrt(y, c, D) ? 0 : 1);
}
}  // namespace yuki3361_neolib

inline unsigned long long run(long long a, long long b, long long c) {
  using namespace yuki3361_neolib;
  if (a < 0) a = -a, b = -b, c = -c;
  const i128 A = a, B = b, C = c;
  const i128 D = B * B - 4 * A * C;
  const i64 lo = floor_div_sqrt(-B, -1, D, 2 * A);  // floor(α)
  const i64 hi = -floor_div_sqrt(B, -1, D, 2 * A);  // ceil(β) = -floor(-β)
  return (unsigned long long)(hi - lo - 1);
}
