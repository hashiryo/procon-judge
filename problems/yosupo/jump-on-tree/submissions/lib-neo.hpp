#pragma once
// 道の k 番目の頂点を HLD の jump で出す。構築 (HL 分解) は Solver の構築子で済ませ、計測区間の中はクエリだけにする。
// 道が k より短いときは jump が -1 を返す。
#include <array>
#include <utility>
#include <vector>
#include "neo/base/ds/tree/HeavyLightDecomposition.hpp"

struct Solver {
  int n;
  std::vector<int> qs, qt, qk, ans;
  HeavyLightDecomposition hld;
  Solver(int n_, const std::vector<int> &a, const std::vector<int> &b,
         std::vector<int> s, std::vector<int> t, std::vector<int> k)
      : n(n_), qs(std::move(s)), qt(std::move(t)), qk(std::move(k)) {
    std::vector<std::array<int, 2>> es(n_ - 1);
    for (int i = 0; i < n_ - 1; ++i) es[i] = {a[i], b[i]};
    hld = HeavyLightDecomposition(n_, es);
  }

  void run() {
    ans.resize(qs.size());
    for (std::size_t i = 0; i < qs.size(); ++i) ans[i] = hld.jump(qs[i], qt[i], qk[i]);
  }

  const std::vector<int> &answer() const { return ans; }
};
