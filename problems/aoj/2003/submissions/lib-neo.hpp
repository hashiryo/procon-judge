#pragma once
// NeoLibrary の geometry (neo/base/core/geo/ の Point、Segment、cross_points) と
// Rational (neo/base/core/algebra/Rational.hpp) で、線分 AB と交わる線分の交点を並べ、
// A から B へ辿って向きが変わる回数を数える。
// 今の Library の提出 (lib-rational.hpp と common.hpp の GeoSolver<Rational<long long, false>>)
// と同じ算法を、Neo の型でこの提出の中に書き直した。common.hpp は mylib の geometry を
// include しているので、提出からは差し替えられない。
// 座標の型だけは long long ではなく __int128 にした。long long では、交わる線分が多い
// ケースで交点の分母が育って和と比較があふれ、今の Library の提出と答えが変わる。
// ここでは約分ありの __int128 で正確に計算する。
#include <algorithm>
#include <array>
#include <utility>
#include <vector>
#include "pj.hpp"
#include "neo/base/core/algebra/Rational.hpp"
#include "neo/base/core/geo/Segment.hpp"

struct Solver {
  using R = Rational<__int128, true>;
  using P = Point<R>;
  using S = Segment<R>;

  array<i64, 4> ab;
  vector<array<i64, 6>> src;
  i64 ans = 0;

  Solver(const array<i64, 4> &ab, const vector<array<i64, 6>> &src)
      : ab(ab), src(src) {}

  void run() {
    S line;
    line.p = P{R(ab[0]), R(ab[1])}, line.q = P{R(ab[2]), R(ab[3])};
    // AB と交わる線分について、交点と「その線を跨ぐと向きが変わるか」を持つ。
    vector<pair<P, bool>> cps;
    for (auto &e : src) {
      S s;
      s.p = P{R(e[0]), R(e[1])}, s.q = P{R(e[2]), R(e[3])};
      auto ps = cross_points(line, s);
      if (ps.size()) cps.emplace_back(ps[0], 1 ^ (bool)e[4] ^ (bool)e[5]);
    }
    if (cps.empty()) {
      ans = 0;
      return;
    }
    // A から B へ辿って、向きが変わる回数を数える。
    std::sort(cps.begin(), cps.end());
    bool cur = cps[0].second;
    ans = 0;
    for (size_t i = 1; i < cps.size(); ++i)
      if (cur ^ cps[i].second) ++ans, cur = !cur;
  }

  i64 answer() const { return ans; }
};
