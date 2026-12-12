#pragma once
#include <array>
#include <vector>
// NeoLibrary の kth_root_mod を k = 3 で呼ぶ。10^5 問の立方根をまとめて測る。
#include "neo/algo/compute/nt/kth_root_mod.hpp"

inline std::vector<long long> run(const std::vector<std::array<unsigned long long, 2>>& qs) {
  std::vector<long long> r;
  r.reserve(qs.size());
  for (const auto& e : qs) r.push_back(kth_root_mod(3, e[0], e[1]));
  return r;
}
