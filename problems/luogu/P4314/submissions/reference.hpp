#pragma once
// 参照実装 (ライブラリを使わない)。区間加算と区間代入と、区間最大・区間の歴史最大の遅延セグメント木。
// 節は最大、歴史最大、加算の累計とその途中の最大、代入の値とその途中の最大を持つ。代入を受けた節では、
// 加算を代入の値に畳み、そのあとの加算は代入の値を動かす。
#include "pj.hpp"

namespace p4314 {
struct Seg {
  static constexpr long long NIL = -(1LL << 62);
  struct Node {
    long long mx, hmx, add, hadd, set, hset;
  };
  int n = 0, sz = 1;
  vector<Node> t;
  void pull(int k) {
    t[k].mx = max(t[k << 1].mx, t[k << 1 | 1].mx);
    t[k].hmx = max(t[k << 1].hmx, t[k << 1 | 1].hmx);
  }
  // 区間に a を足す。ha はこの作用の生存期間の加算の途中の最大。
  void push_add(int k, long long a, long long ha) {
    Node &X = t[k];
    X.hmx = max(X.hmx, X.mx + ha);
    X.mx += a;
    if (X.set == NIL) X.hadd = max(X.hadd, X.add + ha), X.add += a;
    else X.hset = max(X.hset, X.set + ha), X.set += a;
  }
  // 区間を v にする。hv はこの作用の生存期間の代入の途中の最大。
  void push_set(int k, long long v, long long hv) {
    Node &X = t[k];
    X.hmx = max(X.hmx, hv);
    X.mx = v;
    X.hset = max(X.hset, hv), X.set = v;
  }
  void push(int k) {
    Node &X = t[k];
    if (X.add || X.hadd) {
      push_add(k << 1, X.add, X.hadd), push_add(k << 1 | 1, X.add, X.hadd);
      X.add = X.hadd = 0;
    }
    if (X.set != NIL || X.hset != NIL) {
      push_set(k << 1, X.set, X.hset), push_set(k << 1 | 1, X.set, X.hset);
      X.set = X.hset = NIL;
    }
  }
  void add_rec(int k, int nl, int nr, int l, int r, long long x) {
    if (r <= nl || nr <= l) return;
    if (l <= nl && nr <= r) return push_add(k, x, max(x, 0LL));
    push(k);
    const int m = (nl + nr) >> 1;
    add_rec(k << 1, nl, m, l, r, x), add_rec(k << 1 | 1, m, nr, l, r, x);
    pull(k);
  }
  void set_rec(int k, int nl, int nr, int l, int r, long long x) {
    if (r <= nl || nr <= l) return;
    if (l <= nl && nr <= r) return push_set(k, x, x);
    push(k);
    const int m = (nl + nr) >> 1;
    set_rec(k << 1, nl, m, l, r, x), set_rec(k << 1 | 1, m, nr, l, r, x);
    pull(k);
  }
  // 問い。種類 0 は今の最大、1 は歴史最大。
  long long query(int k, int nl, int nr, int l, int r, int kind) {
    if (r <= nl || nr <= l) return NIL;
    if (l <= nl && nr <= r) return kind == 0 ? t[k].mx : t[k].hmx;
    push(k);
    const int m = (nl + nr) >> 1;
    const long long a = query(k << 1, nl, m, l, r, kind), b = query(k << 1 | 1, m, nr, l, r, kind);
    return max(a, b);
  }
  void build(const vector<long long> &a) {
    sz = 1;
    while (sz < n) sz <<= 1;
    t.assign(2 * sz, Node{NIL, NIL, 0, 0, NIL, NIL});
    for (int i = 0; i < n; ++i) t[sz + i] = Node{a[i], a[i], 0, 0, NIL, NIL};
    for (int k = sz - 1; k >= 1; --k) pull(k);
  }
};
}  // namespace p4314

struct Solver {
  int n;
  vector<long long> a;
  Solver(int n_, const vector<long long> &a_) : n(n_), a(a_) {}

  vector<long long> run(const vector<array<long long, 4>> &ops) {
    p4314::Seg seg;
    seg.n = n;
    seg.build(a);
    vector<long long> ans;
    for (auto &e : ops) {
      const int l = (int)e[1], r = (int)e[2];
      if (e[0] == 0 || e[0] == 1) ans.push_back(seg.query(1, 0, seg.sz, l, r, (int)e[0]));
      else if (e[0] == 2) seg.add_rec(1, 0, seg.sz, l, r, e[3]);
      else seg.set_rec(1, 0, seg.sz, l, r, e[3]);
    }
    return ans;
  }
};
