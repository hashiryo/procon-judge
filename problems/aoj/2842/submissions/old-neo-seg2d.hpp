#pragma once
#include <map>
#include "common.hpp"
#include "neo/base/core/algebra/monoid/Sum.hpp"
#include "_shared/old-neo/PointSegmentTree2D.hpp"

// 比べる相手。NeoLibrary の 2027-01-02 までの PointSegmentTree2D の写し (_shared/old-neo/PointSegmentTree2D.hpp) を
// monoid::Sum で使う。lib-neo-seg2d.hpp と同じ重みの型 Counts を渡す。
struct Counts {
  int baking, done;
  Counts() : baking(0), done(0) {}
  Counts(int b, int d) : baking(b), done(d) {}
  Counts &operator+=(const Counts &r) { return baking += r.baking, done += r.done, *this; }
  Counts &operator-=(const Counts &r) { return baking -= r.baking, done -= r.done, *this; }
  friend Counts operator+(Counts l, const Counts &r) { return l += r; }
  friend Counts operator-(Counts l, const Counts &r) { return l -= r; }
};

struct Solver {
  int h, w;
  vector<array<int, 5>> events;
  vector<array<i64, 2>> ans;

  Solver(int h, int w, const vector<array<int, 5>> &events)
      : h(h), w(w), events(events) {}

  void run() {
    auto pts = touched(events);
    vector<int> xc, yc;
    vector<Counts> cur;
    std::map<array<int, 2>, int> idx;
    for (auto &p : pts) {
      idx[p] = (int)cur.size();
      xc.push_back(p[0]), yc.push_back(p[1]), cur.push_back(Counts());
    }
    old_neo::PointSegmentTree2D<monoid::Sum<Counts>> seg(xc, yc, cur);
    ans.clear();
    for (auto &e : events) {
      int c = e[0], y = e[1], x = e[2];
      if (c == 0) {
        int i = idx[{y, x}];
        cur[i] = Counts(1, 0);
        seg.set(i, cur[i]);
      } else if (c == 1) {
        int i = idx[{y, x}];
        if (cur[i].done) {
          cur[i] = Counts(0, 0);
          seg.set(i, cur[i]);
        }
      } else if (c == 2) {
        const Counts s = seg.prod(y, x, e[3] + 1, e[4] + 1);
        ans.push_back({s.done, s.baking});
      } else {
        int i = idx[{y, x}];
        cur[i] = Counts(0, 1);
        seg.set(i, cur[i]);
      }
    }
  }

  const vector<array<i64, 2>> &answer() const { return ans; }
};
