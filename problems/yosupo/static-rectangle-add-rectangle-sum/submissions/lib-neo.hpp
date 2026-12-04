#pragma once
// 2 次元の矩形への加算と矩形の和 (静的)。加算を全部受け取ってから和の問いを掃く。
// 平行移動した 4 つの角と、b を圧縮した Fenwick の 4 つの係数を使う
// (neo/base/ds/2d/RectangleAddRectangleSum.hpp)。
#include <array>
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/ds/2d/RectangleAddRectangleSum.hpp"

struct Solver {
  using mint = ZMod<998244353>;
  std::vector<std::array<int, 5>> adds;
  std::vector<std::array<int, 4>> queries;
  std::vector<int> ans;

  Solver(const std::vector<std::array<int, 5>> &adds_,
         const std::vector<std::array<int, 4>> &queries_)
      : adds(adds_), queries(queries_) {}

  void run() {
    RectangleAddRectangleSum<int, mint> rr;
    for (const auto &e : adds) rr.add(e[0], e[1], e[2], e[3], mint(e[4]));
    for (const auto &e : queries) rr.sum(e[0], e[1], e[2], e[3]);
    const std::vector<mint> got = rr.solve();
    ans.resize(got.size());
    for (std::size_t i = 0; i < got.size(); ++i) ans[i] = (int)got[i].val();
  }

  const std::vector<int> &answers() const { return ans; }
};
