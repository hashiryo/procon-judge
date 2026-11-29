#pragma once
#include "common.hpp"
#include "neo/base/ds/set/PotentializedUnionFind.hpp"

// 経路圧縮つきのポテンシャル付き Union-Find。群は既存の提出と同じ 2 次の特殊線形群
// (common.hpp の Algebra<SL2>) で、積は +、逆元は - で書ける。NeoLibrary の Matrix は
// common.hpp が読む今の Library の Matrix と名前がぶつかるので、重みの型は common.hpp の
// ものを使い、Union-Find だけを NeoLibrary のものにする。
struct MatGroup {
  using T = G;
  static T ti() { return T(); }
  static T op(const T &a, const T &b) { return a + b; }
  static T inv(const T &a) { return -a; }
};

struct Solver {
  PotentializedUnionFind<MatGroup> uf;

  explicit Solver(int n) : uf(n) {}

  int unite(int u, int v, const array<i64, 4> &x) {
    return uf.unite(u, v, to_mat(x)) != 2;
  }

  bool diff(int u, int v, array<i64, 4> &out) {
    const auto d = uf.diff(u, v);
    if (!d) return false;
    from_mat(d->x, out);
    return true;
  }
};
