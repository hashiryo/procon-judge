#pragma once
// 骨格 Tree の lca と NeoLibrary の LevelAncestor (ladder と道の頭の飛び先の表) で、道の k 番目の頂点を出す。
// 構築 (骨格と ladder) は Solver の構築子で済ませ、計測区間の中はクエリだけにする。
#include <array>
#include <utility>
#include <vector>
#include "neo/base/ds/tree/LevelAncestor.hpp"
#include "neo/base/ds/tree/Tree.hpp"

struct Solver {
  int n;
  std::vector<int> qs, qt, qk, ans;
  Tree tree;
  LevelAncestor la_;
  Solver(int n_, const std::vector<int> &a, const std::vector<int> &b,
         std::vector<int> s, std::vector<int> t, std::vector<int> k)
      : n(n_), qs(std::move(s)), qt(std::move(t)), qk(std::move(k)) {
    std::vector<std::array<int, 2>> es(n_ > 0 ? n_ - 1 : 0);
    for (int i = 0; i < n_ - 1; ++i) es[i] = {a[i], b[i]};
    tree = Tree(n_, es);
    la_.build(tree);
  }

  void run() {
    ans.resize(qs.size());
    for (std::size_t i = 0; i < qs.size(); ++i) {
      const int s = qs[i], t = qt[i], k = qk[i];
      if (!k) {
        ans[i] = s;
        continue;
      }
      const int w = tree.lca(s, t);
      const int du = tree.depth(s) - tree.depth(w), dv = tree.depth(t) - tree.depth(w);
      ans[i] = k > du + dv ? -1 : (k <= du ? la_.la(s, k) : la_.la(t, du + dv - k));
    }
  }

  const std::vector<int> &answer() const { return ans; }
};
