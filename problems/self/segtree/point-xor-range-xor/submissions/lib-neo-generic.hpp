#pragma once
#include "pj.hpp"
#include "neo/base/ds/range/SegmentTree.hpp"

// NeoLibrary の SegmentTree に自前の XOR のモノイドを渡す。標準の構造体ではないので、中身は二分木の汎用の形。
// 法則で選ぶ口の lib-neo-law.hpp と比べるための提出。
struct Solver {
  struct XorM {
    using T = i64;
    static T ti() { return 0; }
    static T op(T a, T b) { return a ^ b; }
  };
  SegmentTree<XorM> seg;
  explicit Solver(const vector<i64> &a) : seg(a) {}
  void set(int p, i64 x) { seg.set(p, x); }
  i64 range_xor(int l, int r) { return seg.prod(l, r); }
};
