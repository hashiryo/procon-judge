#pragma once
// 2 回目の土台の強連結成分分解 (problems/_shared/graph/scc2.hpp)。1 回目の lib-graph.hpp は Solver の構築で辺を Graph に写して
// いたが (計測区間の外)、2 回目は辺を写さず、ハーネスから受けた const vector<array<int, 2>>& をそのままアルゴリズムに渡す。
// 入力の条件は今の lib-neo.hpp と同じで、アルゴリズムの中身 (連結リストの隣接、入次数 0 の剥がし、path-based の DFS) も同じ。
#include "pj.hpp"
#include "_shared/graph/scc2.hpp"
struct Solver {
 int n;
 const vector<array<int, 2>>& es;
 graph2::SccResult r;
 Solver(int n, const vector<array<int, 2>>& es): n(n), es(es) {}
 void run() { r= graph2::strongly_connected_components(n, es); }
 int count() const { return r.count; }
 int comp(int v) const { return r.comp[v]; }
};
