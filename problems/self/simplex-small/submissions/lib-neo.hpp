#pragma once
#include <vector>

#include "neo/algo/optimize/simplex/Simplex.hpp"

inline SimplexAnswer run(const std::vector<std::vector<double>> &A, const std::vector<double> &b, const std::vector<double> &c) {
  const auto res= simplex(A, b, c);
  const int status= res.status == SimplexStatus::optimal ? 0 : (res.status == SimplexStatus::infeasible ? 1 : 2);
  return {status, res.value};
}
