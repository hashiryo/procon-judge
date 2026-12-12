#pragma once
#include <utility>
// a x + b y = gcd(a, b) の整数解のうち |x| + |y| が最小のものを返す。同じ最小が複数あれば x <= y。
//
// NeoLibrary の inv_gcd で 0 <= x < b / g の解 (x0, y0) を取る。一般解は
// x = x0 + (b / g) t、y = y0 - (a / g) t で、|x| + |y| は t の凸な折れ線なので、
// x か y が 0 をまたぐ t の近くだけを見れば最小が分かる。
#include "neo/base/core/nt/inv_gcd.hpp"

namespace ntl1e_neolib {
using i64 = long long;
using i128 = __int128;
[[gnu::always_inline]] inline i128 floor_div(i128 p, i128 q) {  // q > 0
  i128 r = p / q;
  if (p % q != 0 && p < 0) --r;
  return r;
}
[[gnu::always_inline]] inline i128 iabs(i128 x) { return x < 0 ? -x : x; }
}  // namespace ntl1e_neolib

inline std::pair<long long, long long> run(unsigned long long a, unsigned long long b) {
  using namespace ntl1e_neolib;
  const auto [g, x0u] = inv_gcd<unsigned long long>(a, b);
  const i64 x0 = (i64)x0u;
  const i64 ap = (i64)(a / g), bp = (i64)(b / g);
  const i64 y0 = (i64)(((i128)g - (i128)a * x0) / (i128)b);
  const i64 tx = (i64)floor_div(-(i128)x0, bp);
  const i64 ty = (i64)floor_div((i128)y0, ap);
  const i64 cands[] = {tx - 2, tx - 1, tx,     tx + 1, tx + 2, ty - 2, ty - 1,
                       ty,     ty + 1, ty + 2, 0};
  i64 best_x = 0, best_y = 0;
  i128 best_norm = 0, best_absx = 0;
  int best_flag = 0;
  bool has = false;
  for (i64 t : cands) {
    const i128 x = (i128)x0 + (i128)bp * t;
    const i128 y = (i128)y0 - (i128)ap * t;
    const i128 norm = iabs(x) + iabs(y);
    const i128 ax = iabs(x);
    const int flag = x <= y ? 0 : 1;  // |x| + |y| が同じなら x <= y を先に見る
    const bool better =
        !has || norm < best_norm ||
        (norm == best_norm &&
         (flag < best_flag ||
          (flag == best_flag && (ax < best_absx || (ax == best_absx && x < best_x)))));
    if (better) {
      has = true, best_norm = norm, best_absx = ax, best_flag = flag;
      best_x = (i64)x, best_y = (i64)y;
    }
  }
  return {best_x, best_y};
}
