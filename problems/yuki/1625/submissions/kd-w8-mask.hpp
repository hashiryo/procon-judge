#pragma once
#include "common.hpp"
#include "_shared/kd/Kd8.hpp"

// 8 分の KD 木 (_shared/kd/Kd8.hpp) で、点の max 更新と長方形の最大を取る。1 点 1 ノードの kd-complete.hpp と書き比べる。
// kd-w8.hpp の選ばれていない所に単位元を畳む版 (MASK)。
struct Engine {
  map<array<int, 2>, int> id;
  Kd8<int, 2, RangeMax, 8, true> kd;

  explicit Engine(const map<array<int, 2>, i64> &points) {
    vector<array<int, 2>> pt;
    vector<i64> v;
    pt.reserve(points.size());
    v.reserve(points.size());
    for (const auto &e : points) {
      id[e.first] = (int)pt.size();
      pt.push_back(e.first);
      v.push_back(e.second);
    }
    kd = Kd8<int, 2, RangeMax, 8, true>(pt, v);
  }

  void mul(int l, int r, i64 s) { kd.mul(id[{l, r}], s); }

  i64 max_in(int l, int r) { return kd.prod({l, l}, {r + 1, r + 1}); }
};

using Solver = TriangleSolver<Engine>;
