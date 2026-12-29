#pragma once
#include "common.hpp"
#include "_shared/sbsearch/gallop_cache.hpp"
// sb_search の候補 (problems/_shared/sbsearch/gallop_cache.hpp): 倍々と二分に加えて、境目の向きが変わるときの中間数を pred の結果を覚えて呼び直さない形。
struct Solver {
  unsigned long long R, S, n;
  std::pair<unsigned long long, unsigned long long> ans;
  Solver(const std::string &r, unsigned long long n) : n(n) { parse_decimal(r, R, S); }
  void run() {
    ans = nearest_of(R, S, sb_search_gallop_cache(n, SbPred{R, S}));
  }
  std::pair<unsigned long long, unsigned long long> answer() const { return ans; }
};
