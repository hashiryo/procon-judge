#pragma once
#include "common.hpp"
#include "_shared/sbsearch/gallop_cache.hpp"
// 濃度の境目になる分数を sb_search で求め、100 を掛けてパーセントにする。
// 述語は SugarWaterBase: 2 つの値の列を並べ替えてしゅくとりで数える。
// 分子と分母の上限は、混ぜたときの分母の最大 den_bound (= max(A_i + B_i) + max(C_j + D_j))。
// 答えの分数は既約で分子 < 分母 <= den_bound なので、その範囲の分数のうち境目に一致する。
// NeoLibrary に sb_search を足したら include を neo に向ける。
struct Solver : SugarWaterBase {
  using SugarWaterBase::SugarWaterBase;
  double ans = 0;

  void run() {
    const auto res = sb_search_gallop_cache(den_bound, *this);
    ans = 100.0 * (double)res[0] / (double)res[1];
  }

  double answer() const { return ans; }
};
