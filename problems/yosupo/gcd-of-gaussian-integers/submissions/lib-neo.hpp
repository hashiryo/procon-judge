#pragma once
// neo の GaussianInteger と gcd で Z[i] の最大公約数を求める。
#include "neo/base/core/nt/gaussian_integer.hpp"

struct Solver {
  GaussianInteger<i64> p, q, g{0, 0};
  Solver(i64 a1, i64 b1, i64 a2, i64 b2) : p{a1, b1}, q{a2, b2} {}
  void run() { g = gcd(p, q); }
  i64 x() const { return g.a; }
  i64 y() const { return g.b; }
};
