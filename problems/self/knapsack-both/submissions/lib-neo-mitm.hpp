#pragma once
// NeoLibrary の Knapsack (neo/algo/optimize/knapsack/Knapsack.hpp) を呼ぶ。半分全列挙。
#include "neo/algo/optimize/knapsack/Knapsack.hpp"
inline long long run(const std::vector<long long> &v, const std::vector<long long> &w, long long cap) {
  Knapsack<long long, long long> k;
  for (size_t i = 0; i < v.size(); ++i) k.add(v[i], w[i]);
  k.build();
  return k.solve(cap);
}
