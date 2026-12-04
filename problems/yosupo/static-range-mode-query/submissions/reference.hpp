#pragma once
// 平方分割のオンラインの方式。値ごとの出現位置の列と、ブロックの組ごとの最頻値の表で答える。
// ブロックの幅は sqrt(n) にする (表は n 個ほどで、1 クエリの端数は O(sqrt(n)) 個)。
// 構築とクエリの両方が計測区間に入る。方式と文献は common.hpp の頭に書いた。
#include <array>
#include <cmath>
#include <vector>

#include "pj.hpp"
#include "common.hpp"

struct Solver {
  range_mode_impl::Occurrence occ;
  range_mode_impl::BlockTable table;

  explicit Solver(const std::vector<int> &a)
      : occ(a), table(occ, std::max(1, (int)std::sqrt((double)a.size()))) {}

  std::array<int, 2> query(int l, int r) {
    const std::array<int, 2> got = range_mode_impl::query(occ, table, l, r);
    return {occ.key[got[0]], got[1]};
  }
};
