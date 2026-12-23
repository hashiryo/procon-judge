#pragma once
#include "pj.hpp"
#include "neo/base/ds/tree/LCA.hpp"

// NeoLibrary の LCA (行きがけ順の区間最小、O(1)) を親の列から作って答える。
struct Solver {
  LCA l;
  Solver(int, const vector<int> &par) : l(par) {}
  int lca(int u, int v) const { return l(u, v); }
};
