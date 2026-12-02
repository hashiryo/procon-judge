#pragma once
#include "pj.hpp"
#include <bit>

// 参照実装。ACL と同じ非再帰の遅延セグ木で、区間加算と区間和 (Library に依存しない)。
// max_right は、l の葉への道の遅延を配ってから、節の和を足しながら ACL と同じく下りる。
struct Solver {
  int n, lg, sz;
  vector<i64> d, lz;  // d[k]: 節 k の和、lz[k]: 子に配っていない加算
  static i64 op(i64 a, i64 b) { return a + b; }
  explicit Solver(const vector<i64> &a) : n((int)a.size()) {
    lg = 0;
    while ((1 << lg) < n) ++lg;
    sz = 1 << lg;
    d.assign(2 * sz, 0), lz.assign(sz, 0);
    for (int i = 0; i < n; ++i) d[sz + i] = a[i];
    for (int k = sz - 1; k >= 1; --k) d[k] = op(d[2 * k], d[2 * k + 1]);
  }
  void all_apply(int k, i64 x, i64 len) {
    d[k] += x * len;
    if (k < sz) lz[k] += x;
  }
  void push(int k, i64 len) {
    if (!lz[k]) return;
    all_apply(2 * k, lz[k], len / 2), all_apply(2 * k + 1, lz[k], len / 2), lz[k] = 0;
  }
  void add(int l, int r, i64 x) {
    if (l >= r) return;
    l += sz, r += sz;
    const int l0 = l, r0 = r;
    for (int i = lg; i >= 1; --i) {
      if (((l >> i) << i) != l) push(l >> i, i64(1) << i);
      if (((r >> i) << i) != r) push((r - 1) >> i, i64(1) << i);
    }
    for (int a = l, b = r, len = 1; a < b; a >>= 1, b >>= 1, len <<= 1) {
      if (a & 1) all_apply(a++, x, len);
      if (b & 1) all_apply(--b, x, len);
    }
    for (int i = 1; i <= lg; ++i) {
      if (((l0 >> i) << i) != l0) d[l0 >> i] = op(d[2 * (l0 >> i)], d[2 * (l0 >> i) + 1]);
      if (((r0 >> i) << i) != r0) d[(r0 - 1) >> i] = op(d[2 * ((r0 - 1) >> i)], d[2 * ((r0 - 1) >> i) + 1]);
    }
  }
  i64 sum(int l, int r) {
    l += sz, r += sz;
    for (int i = lg; i >= 1; --i) {
      if (((l >> i) << i) != l) push(l >> i, i64(1) << i);
      if (((r >> i) << i) != r) push((r - 1) >> i, i64(1) << i);
    }
    i64 sl = 0, sr = 0;
    for (; l < r; l >>= 1, r >>= 1) {
      if (l & 1) sl += d[l++];
      if (r & 1) sr = d[--r] + sr;
    }
    return sl + sr;
  }
  int max_right(int l, i64 k) {
    if (l == n) return n;
    i64 s = 0;
    int r = l + sz;
    for (int i = lg; i >= 1; --i) push(r >> i, i64(1) << i);
    do {
      while (!(r & 1)) r >>= 1;
      if (s + d[r] > k) {
        int len = sz >> (std::bit_width((unsigned)r) - 1);
        while (r < sz) {
          push(r, len);
          len >>= 1;
          r <<= 1;
          if (s + d[r] <= k) s += d[r], ++r;
        }
        return min(r - sz, n);
      }
      s += d[r], ++r;
    } while ((r & -r) != r);
    return n;
  }
};
