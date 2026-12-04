#pragma once
// 平方分割のオンラインの方式で、ブロックの幅を sqrt(n) より詰めた版 (幅 64)。
// 方式は common.hpp と同じで、変えたのは幅だけ。表は (n/64)^2/2 個 (n = 10^5 で 10 MB ほど) になり、
// 構築は O(n^2 / 64) と重くなるが、1 クエリの端数は 64 個ずつで済む。
#include <array>
#include <vector>

#include "pj.hpp"
#include "common.hpp"

struct Solver {
  range_mode_impl::Occurrence occ;
  range_mode_impl::BlockTable table;

  explicit Solver(const std::vector<int> &a) : occ(a), table(occ, 64) {}

  std::array<int, 2> query(int l, int r) {
    const std::array<int, 2> got = range_mode_impl::query(occ, table, l, r);
    return {occ.key[got[0]], got[1]};
  }
};
