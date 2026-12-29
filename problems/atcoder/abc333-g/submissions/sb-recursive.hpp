#pragma once
#include "common.hpp"
#include "_shared/sbsearch/recursive.hpp"
// sb_search の候補 (problems/_shared/sbsearch/recursive.hpp): fastest.hpp の再帰で倍々にする形。
struct Solver {
  unsigned long long R, S, n;
  std::pair<unsigned long long, unsigned long long> ans;
  Solver(const std::string &r, unsigned long long n) : n(n) { parse_decimal(r, R, S); }
  void run() {
    ans = nearest_of(R, S, sb_search_recursive(n, SbPred{R, S}));
  }
  std::pair<unsigned long long, unsigned long long> answer() const { return ans; }
};
