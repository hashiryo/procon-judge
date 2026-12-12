#pragma once
// NeoLibrary の CentroidTree と DynamicTreeNearest で解く。重み 1 の辺で点分木を作り、頂点 0 を有効にしてから、
// 塗る操作を set_active、問いを nearest で受ける。
#include <array>
#include <cstddef>
#include <vector>
#include "pj.hpp"
#include "neo/base/ds/tree/CentroidTree.hpp"
#include "neo/base/ds/tree/DynamicTreeNearest.hpp"

struct Solver {
  int n;
  std::vector<std::array<int, 3>> wes;
  CentroidTree<int> ct;
  DynamicTreeNearest<int> dn;
  static std::vector<std::array<int, 3>> to_weighted(const std::vector<std::array<int, 2>>& es) {
    std::vector<std::array<int, 3>> w(es.size());
    for (std::size_t i = 0; i < es.size(); ++i) w[i] = {es[i][0], es[i][1], 1};
    return w;
  }
  Solver(int n_, const std::vector<std::array<int, 2>>& es)
      : n(n_), wes(to_weighted(es)), ct(n_, wes), dn(ct) {
    if (n > 0) dn.set_active(0, true);
  }
  std::vector<int> run(const std::vector<std::array<int, 2>>& ops) {
    std::vector<int> ans;
    ans.reserve(ops.size());
    for (const auto& e : ops) {
      if (e[0] == 0) dn.set_active(e[1], true);
      else ans.push_back(int(dn.nearest(e[1])));
    }
    return ans;
  }
};
