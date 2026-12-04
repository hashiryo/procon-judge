#pragma once
// NeoLibrary の geometry (neo/base/core/geo/ の Point、Line、Polygon、cross_points)、
// RangeSet (neo/base/ds/set/RangeSet.hpp)、Rational (neo/base/core/algebra/Rational.hpp) で、
// 高さ 1 の帯ごとに多角形が覆う格子の列を数える。
// 今の Library の提出 (lib-rational.hpp と common.hpp の GeoSolver<Rational<long long, false>>)
// と同じ算法。common.hpp は mylib の geometry を include しているので、同じ手順を Neo の型で
// この提出の中に書き直した。
#include <algorithm>
#include <array>
#include <utility>
#include <vector>
#include "pj.hpp"
#include "neo/base/core/algebra/Rational.hpp"
#include "neo/base/core/geo/Polygon.hpp"
#include "neo/base/ds/set/RangeSet.hpp"

struct Solver {
  using R = Rational<long long, false>;
  using P = Point<R>;
  using L = Line<R>;

  // 格子の範囲。問題の座標がこの内側に収まる。
  static constexpr int LO = -2001, HI = 2001;

  vector<array<i64, 2>> src;
  i64 ans = 0;

  explicit Solver(const vector<array<i64, 2>> &src) : src(src) {}

  void run() {
    vector<P> ps(src.size());
    for (size_t i = 0; i < src.size(); ++i) ps[i] = P{R(src[i][0]), R(src[i][1])};
    Polygon<R> g(ps);
    P dir{R(1), R(0)};
    ans = 0;
    // 高さ 1 の帯ごとに、多角形が覆う格子の列を数える。
    for (int y = LO; y < HI; ++y) {
      L lower{P{R(0), R(y)}, dir}, upper{P{R(0), R(y + 1)}, dir};
      vector<R> xd, xu;
      for (auto &e : g.edges()) {
        auto cd = cross_points(lower, e);
        auto cu = cross_points(upper, e);
        if (cd.size() != 1 || cu.size() != 1) continue;
        xd.push_back(cd[0].x), xu.push_back(cu[0].x);
      }
      std::sort(xd.begin(), xd.end()), std::sort(xu.begin(), xu.end());
      RangeSet<int> rs;
      const int m = (int)xd.size();
      int lo = LO;
      for (int i = 0; i < m; ++i) {
        if (i & 1) {
          int hi = (int)std::max(xd[i], xu[i]).ceil();
          if (lo < hi) rs.insert(lo, hi - 1);
        } else lo = (int)std::min(xd[i], xu[i]).floor();
      }
      for (auto [a, b] : rs) ans += b - a + 1;
    }
  }

  i64 answer() const { return ans; }
};
