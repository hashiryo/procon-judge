#pragma once
#include <utility>
#include "pj.hpp"
#include "neo/algo/decide/graph/find_cycle.hpp"
// NeoLibrary の find_cycle_directed (neo/algo/decide/graph/find_cycle.hpp)。隣接の構築も道具の中でするので、
// run() の計測区間に入る。
struct Solver {
  int n;
  std::vector<std::pair<int, int>> es;
  std::vector<int> cyc;

  Solver(int n_, const std::vector<int> &u, const std::vector<int> &v) : n(n_), es(u.size()) {
    for (std::size_t i = 0; i < u.size(); ++i) es[i] = {u[i], v[i]};
  }

  void run() {
    cyc.clear();
    if (auto c = find_cycle_directed(n, es)) cyc = std::move(c->edge);
  }

  const std::vector<int> &cycle() const { return cyc; }
};
