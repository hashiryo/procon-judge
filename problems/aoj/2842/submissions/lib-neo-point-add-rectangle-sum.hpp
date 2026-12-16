#pragma once
#include <algorithm>
#include "common.hpp"
#include "neo/base/ds/2d/PointAddRectangleSum.hpp"

// 点に足せる長方形の和 (座標を先に決めた wavelet matrix と、段ごとの BIT)。
// 焼き中と焼き上がりの 2 つを 1 つの重みにまとめ、触れる点を先に全部渡して、add と sum を
// 交互に呼ぶ。今の Library の lib-bit-2d.hpp と同じ 2 次元 BIT の数え方で、密な格子ではなく
// 触れる点だけを持つ。点の添字は common.hpp の touched(events) の並び (y, x の昇順) から
// 二分探索で引く。common.hpp の PairSum::T は std::pair で += と - を持たないので、重みの型は
// この提出の中で持つ。
struct Solver {
  int h, w;
  vector<array<int, 5>> events;
  vector<array<i64, 2>> ans;

  // 焼き中と焼き上がりの数の組。PointAddRectangleSum の重みは既定の構築と +=、-、-= で足りる。
  struct Counts {
    int baking, done;
    Counts() : baking(0), done(0) {}
    Counts(int b, int d) : baking(b), done(d) {}
    Counts &operator+=(const Counts &r) { return baking += r.baking, done += r.done, *this; }
    Counts &operator-=(const Counts &r) { return baking -= r.baking, done -= r.done, *this; }
    friend Counts operator-(Counts l, const Counts &r) { return l -= r; }
  };

  Solver(int h, int w, const vector<array<int, 5>> &events) : h(h), w(w), events(events) {}

  void run() {
    auto cell = touched(events);
    vector<array<int, 2>> pts(cell.begin(), cell.end());
    const int n = (int)pts.size();
    vector<int> xs(n), ys(n);
    vector<Counts> zero(n);
    for (int i = 0; i < n; ++i) xs[i] = pts[i][0], ys[i] = pts[i][1];
    PointAddRectangleSum<int, Counts> rs(xs, ys, zero);
    // 今の状態を提出の側にも持つ。2 次元 BIT の版は 1 点の和で問い直しているが、同じ値になる。
    vector<Counts> cur(n);
    ans.clear();
    for (auto &e : events) {
      const int c = e[0], y = e[1], x = e[2];
      if (c == 2) {
        const Counts s = rs.sum(y, e[3] + 1, x, e[4] + 1);
        ans.push_back({s.done, s.baking});
        continue;
      }
      const int i = int(std::lower_bound(pts.begin(), pts.end(), array<int, 2>{y, x}) - pts.begin());
      if (c == 0) {
        if (!cur[i].baking) cur[i].baking = 1, rs.add(i, Counts(1, 0));
      } else if (c == 1) {
        if (cur[i].done) cur[i].done = 0, rs.add(i, Counts(0, -1));
      } else {
        if (cur[i].baking) cur[i].baking = 0, rs.add(i, Counts(-1, 0));
        if (!cur[i].done) cur[i].done = 1, rs.add(i, Counts(0, 1));
      }
    }
  }

  const vector<array<i64, 2>> &answer() const { return ans; }
};
