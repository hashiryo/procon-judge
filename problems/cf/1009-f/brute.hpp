#pragma once
// 愚直解 (pj testdata crosscheck 用)。各頂点の部分木を、行きがけ順の区間で 1 頂点ずつ回り、深さごとの頂点数を数えて
// 最大の数のうち最も浅い深さを出す。O(N^2)。小さい入力 (gen.py の seed 1000 以上) でだけ使う。
#include "_shared/tree/brute.hpp"

struct Solver {
  int n;
  const vector<array<int, 2>> &es;
  Solver(int n_, const vector<array<int, 2>> &es_) : n(n_), es(es_) {}
  vector<int> run() {
    BruteTree t(n, es, 0);
    vector<int> ans(n, 0), cnt(n, 0);
    for (int v = 0; v < n; ++v) {
      const int dv = t.depth[v], l = t.tin[v], r = t.tout[v];
      int best = 0, bestd = 0;
      for (int i = l; i < r; ++i) {
        const int d = t.depth[t.pre[i]] - dv;
        if (++cnt[d] > best) best = cnt[d], bestd = d;
        else if (cnt[d] == best && d < bestd) bestd = d;
      }
      ans[v] = bestd;
      for (int i = l; i < r; ++i) cnt[t.depth[t.pre[i]] - dv] = 0;
    }
    return ans;
  }
};
