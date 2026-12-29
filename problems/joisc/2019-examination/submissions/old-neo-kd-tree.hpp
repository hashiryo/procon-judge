#pragma once
// 比べる相手。NeoLibrary の 2026-12-30 までの KdTree (_shared/old-neo/KdTree.hpp に写し) を使う。
#include <map>
#include "common.hpp"
#include "_shared/old-neo/KdTree.hpp"

// 2 次元の kd 木 (Neo) に Z の降順で生徒を足しながら、右上の領域の総和を問い合わせる。
// 点は構築のときに全部渡すので、座標から点の番号を引く表を提出の側に持つ。
struct Engine {
  old_neo::KdTree<int, 2, RangeCount> kdt;
  std::map<array<int, 2>, int> idx;

  explicit Engine(const set<array<int, 2>> &points) {
    vector<array<int, 2>> pt(points.begin(), points.end());
    vector<int> init(pt.size(), 0);
    for (int i = 0; i < (int)pt.size(); ++i) idx[pt[i]] = i;
    kdt = old_neo::KdTree<int, 2, RangeCount>(pt, init);
  }

  void add(int x, int y) { kdt.mul(idx[{x, y}], 1); }

  int count(int x, int y) { return kdt.prod({x, y}, {INF, INF}); }
};

using Solver = OfflineSolver<Engine>;
