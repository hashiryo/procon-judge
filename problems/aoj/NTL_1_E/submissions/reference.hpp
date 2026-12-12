#pragma once
#include <utility>
// 拡張 Euclid を手で書き、a x + b y = gcd(a, b) の解から |x| + |y| が最小のものを選ぶ。
// NeoLibrary を読まない比べ相手。最小のものが複数あるときは x <= y のものを返す。
namespace ntl1e_ref {
using i64 = long long;
[[gnu::always_inline]] inline i64 floor_div(i64 p, i64 q) {  // q > 0
  i64 r = p / q;
  if (p % q != 0 && p < 0) --r;
  return r;
}
[[gnu::always_inline]] inline i64 iabs(i64 x) { return x < 0 ? -x : x; }
}  // namespace ntl1e_ref

inline std::pair<long long, long long> run(unsigned long long a, unsigned long long b) {
  using namespace ntl1e_ref;
  i64 r0 = (i64)a, r1 = (i64)b;
  i64 s0 = 1, s1 = 0;  // a の係数
  i64 t0 = 0, t1 = 1;  // b の係数
  while (r1 != 0) {
    const i64 q = r0 / r1;
    const i64 r2 = r0 - q * r1;
    r0 = r1, r1 = r2;
    const i64 s2 = s0 - q * s1;
    s0 = s1, s1 = s2;
    const i64 t2 = t0 - q * t1;
    t0 = t1, t1 = t2;
  }
  // a s0 + b t0 = r0 = gcd(a, b)。一般解は s0 + (b / g) t、t0 - (a / g) t。
  const i64 g = r0;
  const i64 ap = (i64)(a / (unsigned long long)g), bp = (i64)(b / (unsigned long long)g);
  const i64 tx = floor_div(-s0, bp);
  const i64 ty = floor_div(t0, ap);
  const i64 cands[] = {tx - 2, tx - 1, tx,     tx + 1, tx + 2, ty - 2, ty - 1,
                       ty,     ty + 1, ty + 2, 0};
  i64 best_x = 0, best_y = 0;
  i64 best_norm = 0, best_absx = 0;
  int best_flag = 0;
  bool has = false;
  for (i64 k : cands) {
    const i64 x = s0 + bp * k;
    const i64 y = t0 - ap * k;
    const i64 norm = iabs(x) + iabs(y);
    const i64 ax = iabs(x);
    const int flag = x <= y ? 0 : 1;
    const bool better =
        !has || norm < best_norm ||
        (norm == best_norm &&
         (flag < best_flag ||
          (flag == best_flag && (ax < best_absx || (ax == best_absx && x < best_x)))));
    if (better) {
      has = true, best_norm = norm, best_absx = ax, best_flag = flag;
      best_x = x, best_y = y;
    }
  }
  return {best_x, best_y};
}
