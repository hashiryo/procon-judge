#pragma once
// NeoLibrary の linear_matroid_parity_size を使う。大三角 (u, v, w) を、辺 (u, v) と (v, w) のベクトル e_u - e_v、e_v - e_w の組にする。3 本目の辺 e_w - e_u は 2 本の和なので、選んだ大三角の 3 辺のグラフの閉路が大三角だけなのは、組のベクトルが線形独立なのと同じ。辺を共有する大三角は 2 本のベクトルの張る空間が重なるので、独立にならない。
#include "neo/algo/optimize/matroid/linear_matroid_parity.hpp"

using lmp_z = ZMod<998244353>;

struct Solver {
  int n;
  const vector<array<int, 3>> &tri;
  vector<int> offset, pos;
  vector<lmp_z> val;
  int ans = 0;

  Solver(int n, const vector<array<int, 3>> &tri) : n(n), tri(tri) {
    const int m = tri.size();
    offset.resize(2 * m + 1);
    for (int i = 0; i < m; ++i) {
      const auto [u, v, w] = tri[i];
      offset[2 * i] = (int)pos.size();
      pos.push_back(u), val.push_back(lmp_z(1));
      pos.push_back(v), val.push_back(lmp_z(-1));
      offset[2 * i + 1] = (int)pos.size();
      pos.push_back(v), val.push_back(lmp_z(1));
      pos.push_back(w), val.push_back(lmp_z(-1));
    }
    offset[2 * m] = (int)pos.size();
  }

  void run() { ans = linear_matroid_parity_size(n, offset, pos, val); }

  int answer() const { return ans; }
};
