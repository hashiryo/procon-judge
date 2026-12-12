#pragma once
// 参照実装 (ライブラリを使わない)。区間加算、区間 chmin、区間和、区間最大、区間の歴史最大を取る
// Segment Tree Beats。節は最大と 2 番目の最大、最大の個数、和、歴史最大を持ち、作用はまだ配って
// いない最大側の値 (作用の生存期間の始まり) とその歴史最大、それ以外への加算の累計と途中の最大を
// 分けて持つ。chmin は最大側だけを動かせば済む節で止める。
#include "pj.hpp"

namespace p6242 {
struct Beats {
  static constexpr long long NEG = -(1LL << 61);
  struct Node {
    long long sum, mx, mx2, hmax;
    long long vM0, hM, add, hadd;
    int mxc;
    bool tg;
  };
  int n = 0, sz = 1;
  vector<Node> t;
  static Node leaf(long long x) { return Node{x, x, NEG, x, x, x, 0, 0, 1, false}; }
  static Node null_node() { return Node{0, NEG, NEG, NEG, NEG, NEG, 0, 0, 0, false}; }
  void pull(int k) {
    const Node &L = t[k << 1], &R = t[k << 1 | 1];
    Node &X = t[k];
    X.sum = L.sum + R.sum;
    if (L.mx > R.mx) X.mx = L.mx, X.mxc = L.mxc, X.mx2 = max(L.mx2, R.mx);
    else if (L.mx < R.mx) X.mx = R.mx, X.mxc = R.mxc, X.mx2 = max(L.mx, R.mx2);
    else X.mx = L.mx, X.mxc = L.mxc + R.mxc, X.mx2 = max(L.mx2, R.mx2);
    X.hmax = max(L.hmax, R.hmax);
    X.tg = false;
  }
  void start_tag(int k) {
    Node &X = t[k];
    X.tg = true, X.vM0 = X.hM = X.mx, X.add = 0, X.hadd = 0;
  }
  void apply_add(int k, int len, long long x) {
    Node &X = t[k];
    if (!X.mxc) return;
    if (!X.tg) start_tag(k);
    X.sum += x * len, X.mx += x;
    if (X.mx2 != NEG) X.mx2 += x;
    X.hmax = max(X.hmax, X.mx), X.hM = max(X.hM, X.mx);
    X.add += x, X.hadd = max(X.hadd, X.add);
  }
  void apply_chmin(int k, long long x) {
    Node &X = t[k];
    if (!X.tg) start_tag(k);
    X.sum -= (X.mx - x) * X.mxc;
    X.mx = x;
    X.hmax = max(X.hmax, x), X.hM = max(X.hM, x);
  }
  void push(int k, int len) {
    Node &X = t[k];
    if (!X.tg) return;
    const int clen = len >> 1;
    for (int c = k << 1; c <= (k << 1 | 1); ++c) {
      Node &C = t[c];
      if (!C.mxc) continue;
      if (!C.tg) start_tag(c);
      if (C.mx == X.vM0) {
        // 子の最大側は親の最大側の履歴を重ね、残り (真ん中) は親の加算を足す。
        const long long old = C.mx;
        C.sum += (X.mx - old) * C.mxc;
        C.mx = X.mx;
        C.hmax = max(C.hmax, X.hM), C.hM = max(C.hM, X.hM);
        if (C.mx2 != NEG) {
          C.sum += X.add * (clen - C.mxc), C.mx2 += X.add;
          C.hadd = max(C.hadd, C.add + X.hadd), C.add += X.add;
        }
      } else {
        // 子は丸ごと真ん中。加算を足す。
        const long long old = C.mx;
        C.sum += X.add * clen, C.mx = old + X.add;
        if (C.mx2 != NEG) C.mx2 += X.add;
        C.hmax = max(C.hmax, old + X.hadd), C.hM = max(C.hM, old + X.hadd);
        C.hadd = max(C.hadd, C.add + X.hadd), C.add += X.add;
      }
    }
    X.tg = false;
  }
  void add_rec(int k, int nl, int nr, int l, int r, long long x) {
    if (r <= nl || nr <= l) return;
    if (l <= nl && nr <= r) return apply_add(k, nr - nl, x);
    push(k, nr - nl);
    const int m = (nl + nr) >> 1;
    add_rec(k << 1, nl, m, l, r, x), add_rec(k << 1 | 1, m, nr, l, r, x);
    pull(k);
  }
  void chmin_rec(int k, int nl, int nr, int l, int r, long long x) {
    if (r <= nl || nr <= l || t[k].mx <= x) return;
    if (l <= nl && nr <= r && t[k].mx2 < x) return apply_chmin(k, x);
    push(k, nr - nl);
    const int m = (nl + nr) >> 1;
    chmin_rec(k << 1, nl, m, l, r, x), chmin_rec(k << 1 | 1, m, nr, l, r, x);
    pull(k);
  }
  struct Val {
    long long sum, mx, hmax;
  };
  Val prod_rec(int k, int nl, int nr, int l, int r) {
    if (r <= nl || nr <= l || !t[k].mxc) return Val{0, NEG, NEG};
    if (l <= nl && nr <= r) return Val{t[k].sum, t[k].mx, t[k].hmax};
    push(k, nr - nl);
    const int m = (nl + nr) >> 1;
    if (r <= m) return prod_rec(k << 1, nl, m, l, r);
    if (m <= l) return prod_rec(k << 1 | 1, m, nr, l, r);
    const Val a = prod_rec(k << 1, nl, m, l, r), b = prod_rec(k << 1 | 1, m, nr, l, r);
    return Val{a.sum + b.sum, max(a.mx, b.mx), max(a.hmax, b.hmax)};
  }
  void build(const vector<long long> &a) {
    sz = 1;
    while (sz < n) sz <<= 1;
    t.assign(2 * sz, null_node());
    for (int i = 0; i < n; ++i) t[sz + i] = leaf(a[i]);
    for (int k = sz - 1; k >= 1; --k) pull(k);
  }
};
}  // namespace p6242

struct Solver {
  int n;
  vector<long long> a;
  Solver(int n_, const vector<long long> &a_) : n(n_), a(a_) {}

  vector<long long> run(const vector<array<long long, 4>> &ops) {
    p6242::Beats seg;
    seg.n = n;
    seg.build(a);
    vector<long long> ans;
    for (auto &e : ops) {
      const int l = (int)e[1], r = (int)e[2];
      if (e[0] == 1) seg.add_rec(1, 0, seg.sz, l, r, e[3]);
      else if (e[0] == 2) seg.chmin_rec(1, 0, seg.sz, l, r, e[3]);
      else {
        const auto v = seg.prod_rec(1, 0, seg.sz, l, r);
        ans.push_back(e[0] == 3 ? v.sum : e[0] == 4 ? v.mx : v.hmax);
      }
    }
    return ans;
  }
};
