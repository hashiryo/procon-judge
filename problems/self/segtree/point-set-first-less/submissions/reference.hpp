#pragma once
#include "pj.hpp"
#include <limits>

// 参照実装。葉を [sz, sz + n) に置く非再帰の最小のセグメント木 (Library に依存しない)。
// first_less は ACL の max_right と同じ下り方で、check(prod(l, r)) = (min >= x) の境目を探す。
struct Solver {
  int n, lg, sz;
  vector<i64> d;
  static i64 op(i64 a, i64 b) { return min(a, b); }
  explicit Solver(const vector<i64> &a) : n((int)a.size()) {
    lg = 0;
    while ((1 << lg) < n) ++lg;
    sz = 1 << lg;
    d.assign(2 * sz, numeric_limits<i64>::max());
    for (int i = 0; i < n; ++i) d[sz + i] = a[i];
    for (int k = sz - 1; k >= 1; --k) d[k] = op(d[2 * k], d[2 * k + 1]);
  }
  void set(int p, i64 x) {
    for (d[p += sz] = x; p > 1; p >>= 1) d[p >> 1] = op(d[p], d[p ^ 1]);
  }
  int first_less(int l, i64 x) {
    if (l == n) return n;
    i64 s = numeric_limits<i64>::max();
    int r = l + sz;
    do {
      while (!(r & 1)) r >>= 1;
      if (op(s, d[r]) < x) {
        while (r < sz) {
          r <<= 1;
          if (op(s, d[r]) >= x) s = op(s, d[r]), ++r;
        }
        return min(r - sz, n);
      }
      s = op(s, d[r]), ++r;
    } while ((r & -r) != r);
    return n;
  }
};
