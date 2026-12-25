#pragma once
// NeoLibrary の offline_rectangle_add_point_get (neo/base/ds/2d/rectangle_add_point_get.hpp、sirkit の写し) を使う。同じ問題の写し yosupo_425314.hpp と、
// ライブラリ部分を NeoLibrary から読むほかは同じ中身。
#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>
#include "neo/base/ds/2d/rectangle_add_point_get.hpp"
struct Solver {
  std::vector<RectangleAdd> initial;
  std::vector<RectangleAddPointGetOperation> ops;
  std::vector<long long> ans;
  Solver(const std::vector<std::array<long long, 5>> &rect, const std::vector<std::array<long long, 6>> &query) {
    initial.reserve(rect.size());
    for (const auto &r : rect) initial.push_back(RectangleAdd{r[0], r[1], r[2], r[3], r[4]});
    ops.reserve(query.size());
    for (const auto &q : query) {
      if (q[0] == 0) ops.emplace_back(RectangleAdd{q[1], q[2], q[3], q[4], q[5]});
      else ops.emplace_back(RectanglePointGet{q[1], q[2]});
    }
  }
  void run() {
    const auto r = offline_rectangle_add_point_get(initial, ops);
    ans.assign(r.begin(), r.end());
  }
  const std::vector<long long> &answers() const { return ans; }
};
