#pragma once
// 2 回目の土台の 2-SAT (problems/_shared/graph/two_sat2.hpp)。節の列を辺の列とは別に受ける。辺の並びを写さない点と、1 始まりの
// リテラルを直して節の列を作り直す所を run() の中に置く点が、今の lib-neo.hpp と同じ条件。アルゴリズムの中身 (リテラルの出現の
// CSR、入次数 0 の剥がし、path-based の DFS) も同じ。
#include "pj.hpp"
#include "_shared/graph/two_sat2.hpp"
struct Solver {
 int n;
 const vector<array<int, 2>>& cs;
 vector<int> val;
 Solver(int n, const vector<array<int, 2>>& cs): n(n), cs(cs) {}
 void run() {
  vector<array<int, 2>> c(cs.size());
  for(size_t j= 0; j < cs.size(); ++j) c[j]= {cs[j][0] > 0 ? cs[j][0] - 1 : cs[j][0], cs[j][1] > 0 ? cs[j][1] - 1 : cs[j][1]};
  val= graph2::two_sat(n, c);
 }
 bool satisfiable() const { return !val.empty(); }
 bool value(int i) const { return val[i - 1]; }
};
