#pragma once
#include <map>
#include "common.hpp"
#include "neo/base/ds/kd/KdTree.hpp"

// 生徒を (S, T, S + T) の 3 次元の点として kd 木 (Neo) に静的に載せ、質問ごとに右上の
// 直方体の総和を取る。同じ座標の生徒は、1 つの点の値に人数を載せる。
struct Solver {
  vector<array<int, 2>> st;
  vector<array<int, 3>> qs;
  vector<i64> ans;

  Solver(const vector<array<int, 2>> &st, const vector<array<int, 3>> &qs) : st(st), qs(qs) {}

  void run() {
    map<array<int, 3>, int> mp;
    for (auto &e : st) mp[{e[0], e[1], e[0] + e[1]}] += 1;
    vector<array<int, 3>> pt;
    vector<int> cnt;
    for (auto &[p, c] : mp) pt.push_back(p), cnt.push_back(c);
    KdTree<int, 3, RangeCount> kdt(pt, cnt);
    ans.assign(qs.size(), 0);
    for (size_t i = 0; i < qs.size(); ++i)
      ans[i] = kdt.prod({qs[i][0], qs[i][1], qs[i][2]}, {INF, INF, INF});
  }

  const vector<i64> &answer() const { return ans; }
};
