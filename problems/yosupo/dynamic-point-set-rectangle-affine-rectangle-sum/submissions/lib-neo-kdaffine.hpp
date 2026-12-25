#pragma once
// NeoLibrary の PointRectangleAffineKDTree (neo/base/ds/kd/PointRectangleAffineKDTree.hpp、sirkit の写し) を使う。同じ問題の写し
// yosupo_422756.hpp と、ライブラリ部分を NeoLibrary から読むほかは同じ中身。
#include <array>
#include <optional>
#include <vector>
#include "neo/base/ds/kd/PointRectangleAffineKDTree.hpp"
// 木の構築と最初の N 点の値の設定は、NeoLibrary の提出 (lib-neo.hpp) と同じく計測区間の外に置く。
struct Solver {
  using Tree = PointRectangleAffineKDTree<>;
  int n0;
  const std::vector<std::array<long long, 7>> &queries;
  std::optional<Tree> tree;
  std::vector<long long> ans;
  Solver(const std::vector<std::array<long long, 3>> &points, const std::vector<std::array<long long, 2>> &spots,
         const std::vector<std::array<long long, 7>> &queries_)
      : n0((int)points.size()), queries(queries_) {
    std::vector<Tree::Point> pts;
    pts.reserve(points.size() + spots.size());
    for (const auto &p : points) pts.push_back(Tree::Point{p[0], p[1]});
    for (const auto &s : spots) pts.push_back(Tree::Point{s[0], s[1]});
    tree.emplace(pts);
    for (int i = 0; i < n0; ++i) tree->set(i, points[i][2]);
  }
  void run() {
    int nxt = n0;
    for (const auto &e : queries) {
      if (e[0] == 0) tree->set(nxt++, e[3]);
      else if (e[0] == 1) tree->set((int)e[1], e[2]);
      else if (e[0] == 2) ans.push_back(tree->range_sum(Tree::Rectangle{e[1], e[2], e[3], e[4]}));
      else tree->range_affine(Tree::Rectangle{e[1], e[2], e[3], e[4]}, e[5], e[6]);
    }
  }
  const std::vector<long long> &answers() const { return ans; }
};
