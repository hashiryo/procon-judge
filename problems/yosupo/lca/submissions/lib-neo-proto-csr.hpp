#pragma once
#include "pj.hpp"
#include "_shared/tree-skeleton-proto/HeavyLightDecomposition.hpp"

// 試作 (段 0): 今の HeavyLightDecomposition の写しに、子の CSR を構築のときに常に組む段を足したもの。
// 問いの書き方は lib-neo.hpp と同じ形の Solver で、中身を HLD の lca にする。
struct Solver {
 HeavyLightDecomposition h;
 Solver(int n, const vector<int>& par): h(par) {}
 int lca(int u, int v) { return h.lca(u, v); }
};
