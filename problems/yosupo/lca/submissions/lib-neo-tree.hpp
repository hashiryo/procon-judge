#pragma once
#include "pj.hpp"
#include "neo/base/ds/tree/Tree.hpp"

// NeoLibrary の木の骨格 Tree を親の列から作り、鎖を上がる O(log N) の lca で答える。
struct Solver {
  Tree t;
  Solver(int, const vector<int> &par) : t(par) {}
  int lca(int u, int v) const { return t.lca(u, v); }
};
