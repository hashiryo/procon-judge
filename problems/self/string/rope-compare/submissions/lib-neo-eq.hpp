#pragma once
// NeoLibrary の neo/base/ds/seq/PackedSequence.hpp (葉に要素を詰めた永続の列の木) に、monoid::PolyHash61 をそのまま載せた提出。
// 値の型 T が == を持つので、薄い型をかぶせずに equal と compare が使える。切り捨ては truncate。
// コピー＆ペーストは split3 と merge で、部分列の大小は区間の積の二分探索 (lcp) で比べる。
#include "neo/base/ds/range/segtree/PolyHash61.hpp"
#include "neo/base/ds/seq/PackedSequence.hpp"

struct Solver {
  using P = PackedSequence<monoid::PolyHash61, true, 4>;
  P s;
  int m;
  static bool less(const monoid::PolyHash61::T &x, const monoid::PolyHash61::T &y) { return x.h < y.h; }
  explicit Solver(const string &t, int mm) : m(mm) {
    vector<monoid::PolyHash61::T> v(t.size());
    for (size_t i = 0; i < t.size(); ++i) v[i] = monoid::PolyHash61::from_char(t[i]);
    s = P(v.begin(), v.end());
  }
  void copy_paste(int a, int b, int c) {
    auto [x, y, z] = s.split3(a, b);
    tie(x, z) = s.split(c);
    s = x + y + z;
    s.truncate(m);
    if (P::pool_empty()) P::gc(s);
  }
  int compare(int a, int b, int c, int d) { return s.compare(a, b, c, d, less); }
};
