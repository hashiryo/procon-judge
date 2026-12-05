#pragma once
// NeoLibrary の linear_matroid_parity_prefix_sizes を使う。1773 と同じく、大三角 (u, v, w) を辺 (u, v) と (v, w) の
// ベクトル e_u - e_v、e_v - e_w の組にする。前置きごとの答えは、交代行列 M = sum x_i (a_i b_i^T - b_i a_i^T) の
// rank / 2 を、組を 1 つ足すたびに更新して求める (M と M[B,B] の逆行列を持つ)。
#include "neo/algo/optimize/matroid/linear_matroid_parity.hpp"

using lmp_z = ZMod<998244353>;

struct Solver {
  int n;
  const vector<array<int, 3>> &tri;
  vector<int> offset, pos;
  vector<lmp_z> val;
  vector<int> ans;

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

  void run() { ans = linear_matroid_parity_prefix_sizes(n, offset, pos, val); }

  const vector<int> &answer() const { return ans; }
};
