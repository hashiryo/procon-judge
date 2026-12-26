#pragma once
#include "pj.hpp"
#include "neo/base/ds/2d/Fenwick2D.hpp"

// NeoLibrary の Fenwick2D (2 次元の Fenwick 木)。焼き中と焼き上がりの数を 1 つの組にまとめて持つ。
struct Solver {
  struct Counts {
    int baking = 0, done = 0;
    Counts &operator+=(const Counts &r) { return baking += r.baking, done += r.done, *this; }
    Counts &operator-=(const Counts &r) { return baking -= r.baking, done -= r.done, *this; }
  };
  int h, w;
  const vector<array<int, 5>> &events;
  vector<array<i64, 2>> ans;

  Solver(int h, int w, const vector<array<int, 5>> &events) : h(h), w(w), events(events) {}

  void run() {
    Fenwick2D<Counts> fw(h, w);
    ans.clear();
    for (const auto &e : events) {
      const int c = e[0], y = e[1] - 1, x = e[2] - 1;
      if (c == 2) {
        const Counts s = fw.sum(y, x, e[3], e[4]);
        ans.push_back({s.done, s.baking});
        continue;
      }
      const Counts now = fw.get(y, x);
      if (c == 0) {
        if (!now.baking) fw.add(y, x, {1, 0});
      } else if (c == 1) {
        if (now.done) fw.add(y, x, {0, -1});
      } else if (now.baking || !now.done) {
        fw.add(y, x, {now.baking ? -1 : 0, now.done ? 0 : 1});
      }
    }
  }

  const vector<array<i64, 2>> &answer() const { return ans; }
};
