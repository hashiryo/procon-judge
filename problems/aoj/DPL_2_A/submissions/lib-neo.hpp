#pragma once
#include "neo/algo/optimize/tour/traveling_salesman.hpp"
int solve(int n, const vector<vector<int>> &dist) {
  const auto r = traveling_salesman(n, dist);
  return r ? *r : -1;
}
