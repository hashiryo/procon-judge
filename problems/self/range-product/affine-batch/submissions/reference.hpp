#pragma once
#include "common.hpp"

// 参照実装 (提出でもある)。普通の非再帰のセグメント木で、前処理 O(N)、問い 1 つ O(log N)。
// 前処理も run() の中で行う。
struct Solver {
  int n;
  const vector<Aff> &a;
  const vector<pair<int, int>> &qs;
  vector<Aff> ans;
  int sz = 1;
  vector<Aff> d;

  Solver(int n_, const vector<Aff> &a_, const vector<pair<int, int>> &qs_) : n(n_), a(a_), qs(qs_) {}

  Aff query(int l, int r) const {
    Aff x{1, 0}, y{1, 0};
    for (int p = l + sz, q = r + sz; p < q; p >>= 1, q >>= 1) {
      if (p & 1) x = aff_mul(x, d[p++]);
      if (q & 1) y = aff_mul(d[--q], y);
    }
    return aff_mul(x, y);
  }

  void run() {
    while (sz < n) sz <<= 1;
    d.assign(2 * sz, Aff{1, 0});
    for (int i = 0; i < n; ++i) d[sz + i] = a[i];
    for (int k = sz - 1; k >= 1; --k) d[k] = aff_mul(d[2 * k], d[2 * k + 1]);
    ans.resize(qs.size());
    for (size_t i = 0; i < qs.size(); ++i) ans[i] = query(qs[i].first, qs[i].second);
  }

  const vector<Aff> &answer() const { return ans; }
};
