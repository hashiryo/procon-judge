// NeoLibrary の Convex の問い合わせを使う提出。
#pragma once
#include <algorithm>
#include <utility>
#include "neo/base/core/geo/Convex.hpp"

struct Solver {
  Convex<long long> cv;

  static Convex<long long> make(const vector<array<i64, 2>> &src) {
    std::vector<Point<long long>> ps(src.size());
    for (size_t i = 0; i < src.size(); ++i) ps[i] = Point<long long>{src[i][0], src[i][1]};
    return Convex<long long>(std::move(ps));
  }

  explicit Solver(const vector<array<i64, 2>> &src) : cv(make(src)) {}

  int where(i64 x, i64 y) { return cv.where(Point<long long>{x, y}); }

  i64 extreme(i64 dx, i64 dy) {
    const Point<long long> d{dx, dy};
    const int k = cv.extreme_vertex(d);
    return (i64)dot(cv[k], d);
  }

  array<i64, 4> tangent(i64 x, i64 y) {
    const auto [i, j] = cv.tangent(Point<long long>{x, y});
    i64 x1 = cv[i].x, y1 = cv[i].y, x2 = cv[j].x, y2 = cv[j].y;
    if (x2 < x1 || (x2 == x1 && y2 < y1)) std::swap(x1, x2), std::swap(y1, y2);
    return {x1, y1, x2, y2};
  }
};
