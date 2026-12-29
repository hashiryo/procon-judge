#pragma once
#include "common.hpp"
#include "_shared/sbsearch/lifting.hpp"
// sb_search の候補 (problems/_shared/sbsearch/lifting.hpp): 連の長さの上限を割り算で出し、大きい位から 2 の冪を足せるかを見る形。
struct Solver {
  unsigned long long R, S, n;
  std::pair<unsigned long long, unsigned long long> ans;
  Solver(const std::string &r, unsigned long long n) : n(n) { parse_decimal(r, R, S); }
  void run() {
    ans = nearest_of(R, S, sb_search_lifting(n, SbPred{R, S}));
  }
  std::pair<unsigned long long, unsigned long long> answer() const { return ans; }
};
