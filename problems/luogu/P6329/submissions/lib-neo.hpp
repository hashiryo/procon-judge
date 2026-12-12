#pragma once
// NeoLibrary の CentroidTree と DynamicTreeDistanceRangeSum で解く。重み 1 の辺で点分木を作り、初期値を入れて
// から、復号した操作を set と sum_within で受ける。
#include <array>
#include <cstddef>
#include <vector>
#include "pj.hpp"
#include "neo/base/ds/tree/CentroidTree.hpp"
#include "neo/base/ds/tree/DynamicTreeDistanceRangeSum.hpp"

struct Solver {
  int n;
  std::vector<std::array<int, 3>> wes;
  CentroidTree<int> ct;
  DynamicTreeDistanceRangeSum<int> dr;
  static std::vector<std::array<int, 3>> to_weighted(const std::vector<std::array<int, 2>>& es) {
    std::vector<std::array<int, 3>> w(es.size());
    for (std::size_t i = 0; i < es.size(); ++i) w[i] = {es[i][0], es[i][1], 1};
    return w;
  }
  Solver(int n_, const std::vector<long long>& values, const std::vector<std::array<int, 2>>& es)
      : n(n_), wes(to_weighted(es)), ct(n_, wes), dr(ct) {
    for (int v = 0; v < n; ++v) dr.set(v, values[v]);
  }
  std::vector<long long> run(const std::vector<std::array<long long, 3>>& ops) {
    std::vector<long long> ans;
    ans.reserve(ops.size());
    long long last = 0;
    for (const auto& e : ops) {
      if (e[0] == 0) {
        const int x = int((e[1] ^ last) - 1);
        const long long k = e[2] ^ last;
        const long long s = dr.sum_within(x, int(k));
        ans.push_back(s), last = s;
      } else {
        const int x = int((e[1] ^ last) - 1);
        dr.set(x, e[2] ^ last);
      }
    }
    return ans;
  }
};
