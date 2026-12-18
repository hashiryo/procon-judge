#pragma once
#include "neo/algo/compute/set_fps/permanent.hpp"
int solve(int n, const vector<vector<int>> &a) {
  Matrix<ZMod<998244353>> A(n, n);
  for (int i = 0; i < n; ++i)
    for (int j = 0; j < n; ++j) A[i][j] = a[i][j];
  return permanent(A).val();
}
