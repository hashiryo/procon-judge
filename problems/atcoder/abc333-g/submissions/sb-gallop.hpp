#pragma once
#include "common.hpp"
#include "_shared/sbsearch/gallop.hpp"
// sb_search の候補 (problems/_shared/sbsearch/gallop.hpp): 連の長さを倍々に伸ばして二分する形 (上限は割り算を使わない)。
struct Solver {
  unsigned long long R, S, n;
  std::pair<unsigned long long, unsigned long long> ans;
  Solver(const std::string &r, unsigned long long n) : n(n) { parse_decimal(r, R, S); }
  void run() {
    ans = nearest_of(R, S, sb_search_gallop(n, SbPred{R, S}));
  }
  std::pair<unsigned long long, unsigned long long> answer() const { return ans; }
};
