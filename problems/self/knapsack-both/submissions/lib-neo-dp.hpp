#pragma once
// NeoLibrary の knapsack_01 (neo/algo/optimize/knapsack/knapsack_dp.hpp) を呼ぶ。重さか価値の小さいほうで回す DP。
#include "neo/algo/optimize/knapsack/knapsack_dp.hpp"
inline long long run(const std::vector<long long> &v, const std::vector<long long> &w, long long cap) {
  return knapsack_01(v, w, cap);
}
