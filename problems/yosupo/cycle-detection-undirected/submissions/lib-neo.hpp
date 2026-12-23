#pragma once
#include <utility>
#include "pj.hpp"
#include "neo/algo/decide/graph/find_cycle.hpp"
// NeoLibrary の find_cycle_undirected (neo/algo/decide/graph/find_cycle.hpp)。隣接の構築も道具の中でするので、
// run() の計測区間に入る。
struct Solver {
  int n;
  std::vector<std::pair<int, int>> es;
  std::vector<int> vs, ids;

  Solver(int n_, const std::vector<int> &u, const std::vector<int> &v) : n(n_), es(u.size()) {
    for (std::size_t i = 0; i < u.size(); ++i) es[i] = {u[i], v[i]};
  }

  void run() {
    vs.clear(), ids.clear();
    if (auto c = find_cycle_undirected(n, es)) vs = std::move(c->vertex), ids = std::move(c->edge);
  }

  const std::vector<int> &vertex() const { return vs; }
  const std::vector<int> &edge() const { return ids; }
};
