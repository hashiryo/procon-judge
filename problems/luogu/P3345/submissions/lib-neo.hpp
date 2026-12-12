#pragma once
// NeoLibrary の CentroidTree と DynamicTreeDistanceSum で解く。供給所の最適な頂点 (重みつきの重心) は、
// DynamicTreeDistanceSum の argmin_sum_distance が返す。点分木を根から降りて、原木の向きの兵力が全体の
// 半分を超える子の重心へ進む処理は、型の中で、祖先の殻を子ごとに足して行う。
#include <array>
#include <cstddef>
#include <vector>
#include "pj.hpp"
#include "neo/base/ds/tree/CentroidTree.hpp"
#include "neo/base/ds/tree/DynamicTreeDistanceSum.hpp"

struct Solver {
  CentroidTree<int> ct;
  DynamicTreeDistanceSum<int> ds;
  Solver(int n, const std::vector<std::array<int, 3>>& es) : ct(n, es), ds(ct, es) {}
  std::vector<long long> run(const std::vector<std::array<long long, 2>>& ops) {
    std::vector<long long> ans;
    ans.reserve(ops.size());
    for (const auto& e : ops) {
      ds.add(int(e[0]), e[1]);
      ans.push_back(ds.argmin_sum_distance().first);
    }
    return ans;
  }
};
