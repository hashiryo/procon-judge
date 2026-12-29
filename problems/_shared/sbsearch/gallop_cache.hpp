#pragma once
#include <array>
// Stern-Brocot 木の上で単調な条件 pred の境目になる分数を求める候補。
// pred(a, b) は a/b が境目以下なら真 (小さい分数で真、大きい分数で偽) を返す。
// 返すのは {a, b, c, d} で、a/b は分子と分母がどちらも n 以下で pred が真の最大のもの (無ければ 0/1)。
// c/d は分子と分母がどちらも n 以下で pred が偽の最小のもの (無ければ 1/0)。
// pred(0, 1) と pred(1, 0) は呼ばず、pred に渡すのは既約分数だけ。
// 1 <= n < 2^63。
//
// 端 L = a/b (真側、初めは 0/1) と R = c/d (偽側、初めは 1/0) を持ち、mid = (a+c)/(b+d) が真なら L を、
// 偽なら R を、連の長さを倍々に伸ばして (上限は割り算を使わず、2 倍した増分と n - x の比べで見る) から
// 二分して決める。境目の向きが変わる最初の中間数は、前の向きで偽 (真) と分かった分数そのものなので、
// pred の結果を覚えておいて呼び直さない。
namespace sbsearch_gallop_cache_detail {
using u64 = unsigned long long;
// (x, y) を動く端、 (p, q) を止まった端とする。t 歩進んだ分数は (x + t p)/(y + t q) で、
// その歩数 t を倍々に伸ばして二分で決める。ok(t) は Invert なら !pred、そうでなければ pred で、
// ok(1) は真と分かっている。最大の真の t を返す。cx, cy, chit には、ok(hi) が偽と分かっている
// 分数 (x + hi p)/(y + hi q) が上限に収まるときだけ、それを入れる。
template <bool Invert, class Pred>
inline u64 extend_run(u64 x, u64 y, u64 p, u64 q, u64 n, const Pred& pred, u64& cx, u64& cy, bool& chit) {
  const u64 lx = n - x, ly = n - y;
  u64 lo = 1, hi;
  while (true) {
    const u64 t2 = lo << 1;
    if (t2 * p > lx || t2 * q > ly) {
      hi = t2;
      break;
    }
    const u64 mx = x + t2 * p, my = y + t2 * q;
    const bool r = pred(mx, my);
    if (Invert ? r : !r) {
      hi = t2;
      break;
    }
    lo = t2;
  }
  while (hi - lo > 1) {
    const u64 mid = (lo + hi) >> 1;
    if (mid * p > lx || mid * q > ly) {
      hi = mid;
      continue;
    }
    const u64 mx = x + mid * p, my = y + mid * q;
    const bool r = pred(mx, my);
    if (Invert ? !r : r)
      lo = mid;
    else
      hi = mid;
  }
  if (hi * p <= lx && hi * q <= ly) {
    cx = x + hi * p, cy = y + hi * q, chit = true;
  } else {
    chit = false;
  }
  return lo;
}
}  // namespace sbsearch_gallop_cache_detail
template <class Pred>
inline std::array<unsigned long long, 4> sb_search_gallop_cache(unsigned long long n, const Pred& pred) {
  using namespace sbsearch_gallop_cache_detail;
  u64 a = 0, b = 1, c = 1, d = 0;
  u64 cx = 0, cy = 0;
  bool has = false, cval = false;
  while (true) {
    if (c > n - a || d > n - b) break;
    const u64 mx = a + c, my = b + d;
    bool res;
    if (has && cx == mx && cy == my)
      res = cval;
    else
      res = pred(mx, my);
    has = false;
    bool chit = false;
    if (res) {
      const u64 t = extend_run<false>(a, b, c, d, n, pred, cx, cy, chit);
      if (chit) has = true, cval = false;
      a += t * c, b += t * d;
    } else {
      const u64 t = extend_run<true>(c, d, a, b, n, pred, cx, cy, chit);
      if (chit) has = true, cval = true;
      c += t * a, d += t * b;
    }
  }
  return {a, b, c, d};
}
