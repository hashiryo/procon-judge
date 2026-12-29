#pragma once
// 比べる相手。NeoLibrary の 2026-12-30 までの KdTree (_shared/old-neo/KdTree.hpp に写し) を使う。
#include <map>
#include "common.hpp"
#include "_shared/old-neo/KdTree.hpp"

// kd 木 (Neo)。点は構築のときに全部渡すので、座標から点の番号を引く表を提出の側に持ち、
// set は点の番号で呼ぶ。Neo の直方体は半開 [lo, hi) なので、閉区間の問いは hi を 1 足す。
struct Solver {
  int h, w;
  vector<array<int, 5>> events;
  vector<array<i64, 2>> ans;

  Solver(int h, int w, const vector<array<int, 5>> &events)
      : h(h), w(w), events(events) {}

  void run() {
    auto pts = touched(events);
    vector<array<int, 2>> pt(pts.begin(), pts.end());
    vector<PairSum::T> cur(pt.size(), {0, 0});
    std::map<array<int, 2>, int> idx;
    for (int i = 0; i < (int)pt.size(); ++i) idx[pt[i]] = i;
    old_neo::KdTree<int, 2, PairSum> kdt(pt, cur);
    ans.clear();
    for (auto &e : events) {
      int c = e[0], y = e[1], x = e[2];
      if (c == 0) {
        int i = idx[{y, x}];
        cur[i] = {1, 0};
        kdt.set(i, cur[i]);
      } else if (c == 1) {
        int i = idx[{y, x}];
        if (cur[i].second) {
          cur[i] = {0, 0};
          kdt.set(i, cur[i]);
        }
      } else if (c == 2) {
        auto [baking, done] = kdt.prod({y, x}, {e[3] + 1, e[4] + 1});
        ans.push_back({done, baking});
      } else {
        int i = idx[{y, x}];
        cur[i] = {0, 1};
        kdt.set(i, cur[i]);
      }
    }
  }

  const vector<array<i64, 2>> &answer() const { return ans; }
};
