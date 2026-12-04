#pragma once
// neo の min_of_mod_of_linear で min{ (a x + b) mod m | 0 <= x < n } を求める。
#include "neo/algo/count/nt/floor_sum.hpp"

struct Solver {
  u64 n, m, a, b, res = 0;
  Solver(u64 n_, u64 m_, u64 a_, u64 b_) : n(n_), m(m_), a(a_ % m_), b(b_ % m_) {}
  void run() { res = min_of_mod_of_linear(n, m, a, b); }
  u64 answer() const { return res; }
};
