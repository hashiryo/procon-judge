#pragma once
// 2 回目の土台の二重連結成分分解 (problems/_shared/graph/biconnected_components2.hpp)。辺の並びをテンプレートで受け、写さない。
// 中身 (次数 1 の剥がしと、2-core の CSR と、Hopcroft–Tarjan) は NeoLibrary の biconnected_components と同じ。
#include "pj.hpp"
#include "_shared/graph/biconnected_components2.hpp"
struct Solver {
 int n;
 const vector<array<int, 2>>& es;
 graph2::BiconnectedComponents r;
 Solver(int n, const vector<array<int, 2>>& es): n(n), es(es) {}
 void run() { r= graph2::biconnected_components(n, es); }
 vector<vector<int>> answer() const {
  vector<vector<int>> ret(r.count);
  for(int k= 0; k < r.count; ++k) ret[k].assign(r.vertex.begin() + r.start[k], r.vertex.begin() + r.start[k + 1]);
  return ret;
 }
};
