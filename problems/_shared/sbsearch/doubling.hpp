#pragma once
#include <array>
// Stern-Brocot 木の上で単調な条件 pred の境目になる分数を求める候補 (連の長さの上限を割り算で出す形)。
// pred(a, b) は a/b が境目以下なら真 (小さい分数で真、大きい分数で偽) を返す。
// 返すのは {a, b, c, d} で、a/b は分子と分母がどちらも n 以下で pred が真の最大のもの (無ければ 0/1)。
// c/d は分子と分母がどちらも n 以下で pred が偽の最小のもの (無ければ 1/0)。
// pred(0, 1) と pred(1, 0) は呼ばず、pred に渡すのは既約分数だけ。
// 1 <= n < 2^63。
//
// 端 L = a/b (真側) と R = c/d (偽側) を持ち、mid = (a+c)/(b+d) が真なら L を、偽なら R を進める。
// 進める歩数の上限 T = min((n - x)/p, (n - y)/q) を割り算で出してから、倍々に伸ばして二分する。
namespace sbsearch_doubling_detail {
using u64 = unsigned long long;
template <bool Invert, class Pred>
inline u64 extend_run(u64 x, u64 y, u64 p, u64 q, u64 T, const Pred& pred) {
  auto ok = [&](u64 t) {
    const bool r = pred(x + t * p, y + t * q);
    return Invert ? !r : r;
  };
  u64 lo = 1;
  if (T == 1) return 1;
  u64 hi;
  u64 step = 2;
  while (true) {
    if (step > T) {
      hi = T + 1;
      break;
    }
    if (ok(step)) {
      lo = step;
      if (step > T / 2) {
        hi = T + 1;
        break;
      }
      step <<= 1;
    } else {
      hi = step;
      break;
    }
  }
  while (hi - lo > 1) {
    const u64 mid = lo + ((hi - lo) >> 1);
    if (ok(mid))
      lo = mid;
    else
      hi = mid;
  }
  return lo;
}
}  // namespace sbsearch_doubling_detail
template <class Pred>
inline std::array<unsigned long long, 4> sb_search_doubling(unsigned long long n, const Pred& pred) {
  using namespace sbsearch_doubling_detail;
  u64 a = 0, b = 1, c = 1, d = 0;
  while (true) {
    if (c > n - a || d > n - b) break;
    if (pred(a + c, b + d)) {
      u64 T = ~0ull;
      if (c) T = (n - a) / c;
      if (d) {
        const u64 v = (n - b) / d;
        if (v < T) T = v;
      }
      const u64 t = extend_run<false>(a, b, c, d, T, pred);
      a += t * c, b += t * d;
    } else {
      u64 T = ~0ull;
      if (a) T = (n - c) / a;
      if (b) {
        const u64 v = (n - d) / b;
        if (v < T) T = v;
      }
      const u64 t = extend_run<true>(c, d, a, b, T, pred);
      c += t * a, d += t * b;
    }
  }
  return {a, b, c, d};
}
