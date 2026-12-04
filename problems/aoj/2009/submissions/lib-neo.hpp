#pragma once
// NeoLibrary の geometry (neo/base/core/geo/ の Point、Segment、cross_points) と
// Rational (neo/base/core/algebra/Rational.hpp) で、線分を 1 本ずつ足しながら増える領域の数を数える。
// 今の Library の提出 (lib-rational.hpp と common.hpp の GeoSolver<Rational<long long, false>>)
// と同じ算法。common.hpp は mylib の geometry を include しているので、同じ手順を Neo の型で
// この提出の中に書き直した。
#include <array>
#include <utility>
#include <vector>
#include "pj.hpp"
#include "neo/base/core/algebra/Rational.hpp"
#include "neo/base/core/geo/Segment.hpp"

struct Solver {
  using R = Rational<long long, false>;
  using P = Point<R>;
  using S = Segment<R>;

  vector<array<i64, 4>> src;
  i64 ans = 0;

  explicit Solver(const vector<array<i64, 4>> &src) : src(src) {}

  void run() {
    // 線分を 1 本ずつ足していき、増える領域の数を数える。新しい線分が
    // 既存の線分と交わるたびに 1 つ増える。同じ点での重複は数えない。
    ans = 1;
    vector<S> ss;
    for (auto &e : src) {
      S s;
      s.p = P{R(e[0]), R(e[1])}, s.q = P{R(e[2]), R(e[3])};
      ++ans;
      vector<P> ps{s.p, s.q};
      for (auto &t : ss) {
        auto cp = cross_points(s, t);
        if (!cp.size()) continue;
        bool fresh = true;
        for (auto &p : ps) fresh &= cp[0] != p;
        if (fresh) ++ans, ps.push_back(cp[0]);
      }
      ss.push_back(s);
    }
  }

  i64 answer() const { return ans; }
};
