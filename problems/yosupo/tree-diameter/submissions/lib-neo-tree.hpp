#pragma once
#include <array>
#include <cstddef>
#include <vector>
#include "pj.hpp"
#include "neo/algo/compute/tree/TreeDiameter.hpp"
#include "neo/base/ds/tree/Tree.hpp"
// 木の直径と中心を NeoLibrary の TreeDiameter で求める。骨格 Tree は構築 (計測区間の外) で組み、辺の重みは
// 骨格の決まりに合わせて子の頂点に載せる。run() は骨格と重みの配列から直径を出すだけで、手書きの幅優先は持たない。
struct Solver {
  Tree tree;
  std::vector<long long> w;
  TreeDiameter<long long> d;
  Solver(int n, const std::vector<int> &a, const std::vector<int> &b,
         const std::vector<long long> &c)
      : w(std::size_t(n), 0) {
    std::vector<std::array<int, 2>> es(a.size());
    for (std::size_t i = 0; i < a.size(); ++i) es[i] = {a[i], b[i]};
    tree = Tree(n, es);
    for (std::size_t i = 0; i < a.size(); ++i)
      w[std::size_t(tree.parent(a[i]) == b[i] ? a[i] : b[i])] = c[i];
  }

  void run() { d = tree_diameter(tree, w); }

  long long weight() const { return d.length; }
  const std::vector<int> &path() const { return d.path; }
};
