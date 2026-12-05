#pragma once
// NeoLibrary の neo/base/ds/seq/PackedSequence.hpp (葉に要素を詰めた永続の列の木) に、葉へ文字を詰める形の
// monoid::PolyHash61Char を載せた提出。葉は char、節はハッシュの値 (24 byte) を持つので、要素の型がハッシュの値の
// ときより置き場が小さくなる。切り捨ては truncate。
// コピー＆ペーストは split3 と merge で、部分列の大小は区間の積の二分探索 (lcp) で比べ、次の 1 文字は char の大小で見る。
#include "neo/base/ds/range/segtree/PolyHash61.hpp"
#include "neo/base/ds/seq/PackedSequence.hpp"

struct Solver {
  using P = PackedSequence<monoid::PolyHash61Char, true, 8>;
  P s;
  int m;
  explicit Solver(const string &t, int mm) : s(t.begin(), t.end()), m(mm) {}
  void copy_paste(int a, int b, int c) {
    auto [x, y, z] = s.split3(a, b);
    tie(x, z) = s.split(c);
    s = x + y + z;
    s.truncate(m);
    if (P::pool_empty()) P::gc(s);
  }
  int compare(int a, int b, int c, int d) { return s.compare(a, b, c, d); }
};
