#pragma once
// NeoLibrary の BipartiteMatching (neo/algo/optimize/matching/BipartiteMatching.hpp) の max_independent_set。
// マッチングを求めてから、Dulmage-Mendelsohn 分解で点被覆の側を決める。
#include "neo/algo/optimize/matching/BipartiteMatching.hpp"
struct Solver {
 int L, R;
 const vector<array<int, 2>>& e;
 vector<int> s;
 Solver(int l, int r, const vector<array<int, 2>>& edges): L(l), R(r), e(edges) {}
 void run() { s= BipartiteMatching(L, R, e).max_independent_set(); }
 vector<int> answer() const { return s; }
};
