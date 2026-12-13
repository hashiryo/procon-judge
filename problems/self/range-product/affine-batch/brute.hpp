#pragma once
#include "common.hpp"

// 愚直解 (提出ではない)。問いごとに [l, r) を左から掛ける。参照実装と小さい入力で突き合わせる。
struct Solver {
  int n;
  const vector<Aff> &a;
  const vector<pair<int, int>> &qs;
  vector<Aff> ans;

  Solver(int n_, const vector<Aff> &a_, const vector<pair<int, int>> &qs_) : n(n_), a(a_), qs(qs_) {}

  void run() {
    ans.resize(qs.size());
    for (size_t i = 0; i < qs.size(); ++i) {
      Aff x{1, 0};
      for (int j = qs[i].first; j < qs[i].second; ++j) x = aff_mul(x, a[j]);
      ans[i] = x;
    }
  }

  const vector<Aff> &answer() const { return ans; }
};
