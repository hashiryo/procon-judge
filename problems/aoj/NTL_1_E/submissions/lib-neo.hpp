#pragma once
#include <utility>
// a x + b y = gcd(a, b) の整数解のうち |x| + |y| が最小のものを返す。同じ最小が複数あれば x <= y。
//
// NeoLibrary の inv_gcd で 0 <= x < b / g の解 (x0, y0) を取る。一般解は
// x = x0 + (b / g) t、y = y0 - (a / g) t で、|x| + |y| は t の凸な折れ線なので、
// x か y が 0 をまたぐ t の近くだけを見れば最小が分かる。x0 < b / g から
// -x0 / (b / g) ∈ (-1, 0]、|y0| <= a / g から y0 / (a / g) ∈ [-1, 1] なので、
// t = -3 から 3 までで足りる。a, b <= 10^9 では途中の値も 64 bit に収まる。
#include "neo/base/core/nt/inv_gcd.hpp"

inline std::pair<long long, long long> run(unsigned long long a, unsigned long long b) {
  using i64 = long long;
  const auto [g, x0u] = inv_gcd<unsigned long long>(a, b);
  const i64 x0 = (i64)x0u;
  const i64 ap = (i64)(a / g), bp = (i64)(b / g);
  const i64 y0 = ((i64)g - (i64)a * x0) / (i64)b;
  i64 best_x = 0, best_y = 0, best_norm = 0, best_ax = 0;
  int best_flag = 0;
  bool has = false;
  for (i64 t = -3; t <= 3; ++t) {
    const i64 x = x0 + bp * t;
    const i64 y = y0 - ap * t;
    const i64 ax = x < 0 ? -x : x;
    const i64 ay = y < 0 ? -y : y;
    const i64 norm = ax + ay;
    const int flag = x <= y ? 0 : 1;  // |x| + |y| が同じなら x <= y を先に見る
    const bool better =
        !has || norm < best_norm ||
        (norm == best_norm &&
         (flag < best_flag ||
          (flag == best_flag && (ax < best_ax || (ax == best_ax && x < best_x)))));
    if (better) {
      has = true, best_norm = norm, best_ax = ax, best_flag = flag;
      best_x = x, best_y = y;
    }
  }
  return {best_x, best_y};
}
