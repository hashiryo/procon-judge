#pragma once
// NeoLibrary の StaticRangeLIS (neo/base/ds/range/StaticRangeLIS.hpp、sirkit の写し) を使う。同じ問題の写し yosupo_424985.hpp と、
// ライブラリ部分を NeoLibrary から読むほかは同じ中身。
#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>
#include "neo/base/ds/range/StaticRangeLIS.hpp"
// 提出の main はクエリをまとめて解く static_range_lis_lengths を使うが、このハーネスはクエリを 1 つずつ渡すので、
// 同じ部品の 1 つずつ答える StaticRangeLIS を使う。
struct Solver {
  StaticRangeLIS lis;
  explicit Solver(const std::vector<int> &p) : lis(p) {}
  int query(int l, int r) { return (int)lis.length((std::size_t)l, (std::size_t)r); }
};
