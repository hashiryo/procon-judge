#pragma once
// NeoLibrary の StaticRangeProduct (neo/base/ds/range/StaticRangeProduct.hpp)。
// M が inv と commute を名乗るので、接頭辞の積に選ばれる。
// 区間は inv(pre[l]) と pre[r] の積で出す。構築は計測区間の外 (Solver の構築子)、クエリだけを測る。
#include "pj.hpp"
#include "neo/base/ds/range/StaticRangeProduct.hpp"
struct Solver {
 struct Sum {
  using T= i64;
  using commute= void;
  static T ti() { return 0; }
  static T op(T a, T b) { return a + b; }
  static T inv(T a) { return -a; }
 };
 StaticRangeProduct<Sum> srp_;
 const vector<array<int, 2>>& queries;
 vector<i64> ans;
 Solver(const vector<i64>& a, const vector<array<int, 2>>& qs): srp_(a), queries(qs), ans(qs.size()) {}
 void run() {
  for (std::size_t i= 0; i < queries.size(); ++i) ans[i]= srp_.prod(queries[i][0], queries[i][1]);
 }
 const vector<i64>& answers() const { return ans; }
};
