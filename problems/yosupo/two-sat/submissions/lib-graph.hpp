#pragma once
// NeoLibrary の two_sat を、土台の辺の列の型 (problems/_shared/graph/) を受ける形に写した版 (_shared/graph/two_sat.hpp)。
// 中で組む隣接 (リテラルの出現の CSR を 1 つだけ組む) と剥がしと path-based の DFS は NeoLibrary と同じで、変えたのは
// 入力の受け方だけ。1 始まりのリテラルを直して Graph を組む所は、NeoLibrary の版が run() の中で節の列を作り直している
// のと揃えて、run() の中に置く。
#include "pj.hpp"
#include "_shared/graph/two_sat.hpp"
struct Solver {
 int n;
 const vector<array<int, 2>>& cs;
 vector<int> val;
 Solver(int n, const vector<array<int, 2>>& cs): n(n), cs(cs) {}
 void run() {
  graph::Graph g(n, cs.size());
  for(size_t j= 0; j < cs.size(); ++j) g.es[j]= {cs[j][0] > 0 ? cs[j][0] - 1 : cs[j][0], cs[j][1] > 0 ? cs[j][1] - 1 : cs[j][1]};
  val= graph_two_sat(g);
 }
 bool satisfiable() const { return !val.empty(); }
 bool value(int i) const { return val[i - 1]; }
};
