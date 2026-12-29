#pragma once
#include "common.hpp"
#include "neo/base/core/nt/stern_brocot.hpp"
// NeoLibrary の sb_search を呼ぶ。x64-gcc の CI のランナーで書き比べの 5 通りのうち最も速かった形。
struct Solver {
  unsigned long long R, S, n;
  std::pair<unsigned long long, unsigned long long> ans;
  Solver(const std::string &r, unsigned long long n) : n(n) { parse_decimal(r, R, S); }
  void run() {
    ans = nearest_of(R, S, sb_search(n, SbPred{R, S}));
  }
  std::pair<unsigned long long, unsigned long long> answer() const { return ans; }
};
