#pragma once
#include "common.hpp"
#include "_shared/sbsearch/gallop_cache.hpp"
// 書き比べの候補 (gallop_cache.hpp) を呼ぶ。NeoLibrary に sb_search を足したら include を neo に向ける。
struct Solver {
  unsigned long long R, S, n;
  std::pair<unsigned long long, unsigned long long> ans;
  Solver(const std::string &r, unsigned long long n) : n(n) { parse_decimal(r, R, S); }
  void run() {
    ans = nearest_of(R, S, sb_search_gallop_cache(n, SbPred{R, S}));
  }
  std::pair<unsigned long long, unsigned long long> answer() const { return ans; }
};
