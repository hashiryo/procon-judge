#pragma once
#include "pj.hpp"
#include <limits>

// 参照実装。ACL と同じ非再帰の遅延セグ木で、区間代入と区間最小 (Library に依存しない)。
// first_less は、l の葉への道の代入を配ってから、区間最小を足しながら ACL と同じく下りる。
struct Solver {
  int n, lg, sz;
  vector<i64> d, lz;
  vector<char> fl;
  static i64 op(i64 a, i64 b) { return min(a, b); }
  explicit Solver(const vector<i64> &a) : n((int)a.size()) {
    lg = 0;
    while ((1 << lg) < n) ++lg;
    sz = 1 << lg;
    d.assign(2 * sz, numeric_limits<i64>::max()), lz.assign(sz, 0), fl.assign(sz, 0);
    for (int i = 0; i < n; ++i) d[sz + i] = a[i];
    for (int k = sz - 1; k >= 1; --k) d[k] = op(d[2 * k], d[2 * k + 1]);
  }
  void all_apply(int k, i64 x) {
    d[k] = x;
    if (k < sz) lz[k] = x, fl[k] = 1;
  }
  void push(int k) {
    if (!fl[k]) return;
    all_apply(2 * k, lz[k]), all_apply(2 * k + 1, lz[k]), fl[k] = 0;
  }
  void assign(int l, int r, i64 x) {
    if (l >= r) return;
    l += sz, r += sz;
    const int l0 = l, r0 = r;
    for (int i = lg; i >= 1; --i) {
      if (((l >> i) << i) != l) push(l >> i);
      if (((r >> i) << i) != r) push((r - 1) >> i);
    }
    for (int a = l, b = r; a < b; a >>= 1, b >>= 1) {
      if (a & 1) all_apply(a++, x);
      if (b & 1) all_apply(--b, x);
    }
    for (int i = 1; i <= lg; ++i) {
      if (((l0 >> i) << i) != l0) d[l0 >> i] = op(d[2 * (l0 >> i)], d[2 * (l0 >> i) + 1]);
      if (((r0 >> i) << i) != r0) d[(r0 - 1) >> i] = op(d[2 * ((r0 - 1) >> i)], d[2 * ((r0 - 1) >> i) + 1]);
    }
  }
  int first_less(int l, i64 x) {
    if (l == n) return n;
    i64 s = numeric_limits<i64>::max();
    int r = l + sz;
    for (int i = lg; i >= 1; --i) push(r >> i);
    do {
      while (!(r & 1)) r >>= 1;
      if (op(s, d[r]) < x) {
        while (r < sz) {
          push(r);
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
