#pragma once
// NeoLibrary の neo/base/ds/seq/PackedSequence.hpp (葉に要素を詰めた永続の列の木) に、葉へ文字を詰める形の
// monoid::PolyHash61Char を載せた提出。部分列の大小は、同じ木の 2 つの区間を直接降りる lcp_descent で比べる。
// 区間を切り出さずに先頭がそろった節をハッシュごとに飛ばすので、切り出して 2 本の木を降りる形より速い。
// 葉の大きさは D = 32 (葉の表を持つので、葉の一部の積も軽い)。
#include "neo/base/ds/range/segtree/PolyHash61.hpp"
#include "neo/base/ds/seq/PackedSequence.hpp"

struct Solver {
  using P = PackedSequence<monoid::PolyHash61Char, true, 32>;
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
  int compare(int a, int b, int c, int d) {
    const int k = s.lcp_descent(a, b, c, d), n1 = b - a, n2 = d - c;
    if (k == (n1 < n2 ? n1 : n2)) return (n1 > n2) - (n1 < n2);
    const int r = s.get(a + k) < s.get(c + k) ? -1 : 1;
    if (P::pool_empty()) P::gc(s);
    return r;
  }
};
