#pragma once
// 長方形の加算と点の取得を、neo の OfflineRectangleAddPointGet
// (neo/base/ds/2d/OfflineRectangleAddPointGet.hpp、2 進カウンタの分割統治) で解く。
// ハーネスは全クエリを先に渡すので、オフラインの解き方が使える。bit2d-flat.hpp の
// オンラインの RectangleAddPointGet と同じ問題を、こちらの部品で解いたもの。
#include <array>
#include <vector>
#include "neo/base/ds/2d/OfflineRectangleAddPointGet.hpp"
#include "pj.hpp"

struct Solver {
  Solver(const vector<array<i64, 5>> &rect, const vector<array<i64, 6>> &query)
      : rect_(rect), query_(query) {}

  void run() {
    OfflineRectangleAddPointGet<i64, i64> offline;
    for (const auto &e : rect_) offline.add(e[0], e[1], e[2], e[3], e[4]);
    for (const auto &e : query_) {
      if (e[0] == 0)
        offline.add(e[1], e[2], e[3], e[4], e[5]);
      else
        offline.get(e[1], e[2]);
    }
    ans_ = offline.solve();
  }

  const vector<i64> &answers() const { return ans_; }

 private:
  const vector<array<i64, 5>> &rect_;
  const vector<array<i64, 6>> &query_;
  vector<i64> ans_;
};
