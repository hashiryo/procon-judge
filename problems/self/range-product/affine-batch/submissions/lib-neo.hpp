#pragma once
// NeoLibrary の offline_range_product (neo/base/engine/query/offline_range_product.hpp)。
// 列を半分に分ける分割統治で、節の真ん中から左右への積を作り、真ん中をまたぐ問いに答える。
// 前計算と問いを合わせて O((N + Q) log N) 回の積で、記憶は O(N + Q)。
#include "common.hpp"
#include "neo/base/engine/query/offline_range_product.hpp"

struct Solver {
  int n;
  const vector<Aff> &a;
  const vector<pair<int, int>> &qs;
  vector<Aff> ans;

  Solver(int n_, const vector<Aff> &a_, const vector<pair<int, int>> &qs_) : n(n_), a(a_), qs(qs_) {}

  void run() { ans = offline_range_product<AffMonoid>(a, qs); }

  const vector<Aff> &answer() const { return ans; }
};
