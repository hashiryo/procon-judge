#pragma once
// procon-judge の problems/_shared/seqbal/PackedSequenceWB.hpp (PackedSequence の釣り合いを重み平衡に替えたもの) に、葉へ文字を詰める形の
// monoid::PolyHash61Char を載せた提出。PolyHash61Char は葉に LEAF_K = 8 文字ごとのハッシュの表を持つので、
// 葉を D = 32 文字まで大きくしても、区間の積が葉の一部に当たるときの手間が少ない。切り捨ては truncate。
// コピー＆ペーストは split3 と merge で、部分列の大小は s.compare (区間の積の二分探索) で比べる。compare は
// ます全体が一致するかを見て、短い長さは積を作らずに要素を直接比べる。
#include "neo/base/ds/string/PolyHash61.hpp"
#include "_shared/seqbal/PackedSequenceWB.hpp"

struct Solver {
  using P = PackedSequenceWB<monoid::PolyHash61Char, true, 32>;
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
