#pragma once
// NeoLibrary の static_rectangle_add_rectangle_sum (neo/base/ds/2d/StaticRectangleAddRectangleSum.hpp、sirkit の写し) を使う。同じ問題の写し yosupo_425803.hpp と、
// ライブラリ部分を NeoLibrary から読むほかは同じ中身。
#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>
#include "neo/base/ds/2d/StaticRectangleAddRectangleSum.hpp"
struct Solver {
  std::vector<StaticRectangleAdd> adds;
  std::vector<StaticRectangleSumQuery> qs;
  std::vector<int> ans;
  Solver(const std::vector<std::array<int, 5>> &a, const std::vector<std::array<int, 4>> &q) {
    adds.reserve(a.size());
    for (const auto &e : a) adds.push_back(StaticRectangleAdd{e[0], e[1], e[2], e[3], e[4]});
    qs.reserve(q.size());
    for (const auto &e : q) qs.push_back(StaticRectangleSumQuery{e[0], e[1], e[2], e[3]});
  }
  void run() {
    const auto r = static_rectangle_add_rectangle_sum(adds, qs);
    ans.assign(r.begin(), r.end());
  }
  const std::vector<int> &answers() const { return ans; }
};
