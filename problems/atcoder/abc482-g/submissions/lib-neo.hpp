#pragma once
// NeoLibrary の linear_matroid_parity_size を使う。頂点 i に A_i 次元の区画を割り当て、辺 (u, v) の両端の要素を組にする。
// 頂点 u の k 本目の辺の要素には、u の区画に座標 j の値 k^j を入れたベクトル (ヴァンデルモンド) を置く。A_u 個までならどの選び方も独立なので、この線形マトロイドは「頂点 i の要素は A_i 個まで」の分割マトロイドになり、最大の組の数が辺数の最大になる。
#include "neo/algo/optimize/matroid/linear_matroid_parity.hpp"

using lmp_z = ZMod<998244353>;

struct Solver {
  const vector<Case> &cases;
  vector<int> r, ans;
  vector<vector<int>> offset, pos;
  vector<vector<lmp_z>> val;

  Solver(const vector<Case> &cases) : cases(cases) {
    const int t = cases.size();
    r.resize(t), offset.resize(t), pos.resize(t), val.resize(t);
    for (int ti = 0; ti < t; ++ti) {
      const Case &c = cases[ti];
      const int m = c.e.size();
      // 頂点 v の区画は st[v] から st[v] + a[v] まで。
      vector<int> st(c.n + 1, 0);
      for (int v = 0; v < c.n; ++v) st[v + 1] = st[v] + c.a[v];
      r[ti] = st[c.n];
      offset[ti].resize(2 * m + 1);
      pos[ti].clear(), val[ti].clear();
      vector<int> cnt(c.n, 0);
      for (int i = 0; i < m; ++i) {
        const auto [u, v] = c.e[i];
        const int ku = cnt[u]++, kv = cnt[v]++;
        // 要素 2i は端点 u の区画、要素 2i+1 は端点 v の区画。
        offset[ti][2 * i] = (int)pos[ti].size();
        lmp_z pw(1);
        for (int j = 0; j < c.a[u]; ++j, pw *= lmp_z(ku)) pos[ti].push_back(st[u] + j), val[ti].push_back(pw);
        offset[ti][2 * i + 1] = (int)pos[ti].size();
        pw = lmp_z(1);
        for (int j = 0; j < c.a[v]; ++j, pw *= lmp_z(kv)) pos[ti].push_back(st[v] + j), val[ti].push_back(pw);
      }
      offset[ti][2 * m] = (int)pos[ti].size();
    }
  }

  void run() {
    ans.resize(cases.size());
    for (size_t ti = 0; ti < cases.size(); ++ti) ans[ti] = linear_matroid_parity_size(r[ti], offset[ti], pos[ti], val[ti]);
  }

  const vector<int> &answer() const { return ans; }
};
