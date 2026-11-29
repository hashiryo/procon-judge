#pragma once
#include "common.hpp"
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/ds/set/PotentializedUnionFind.hpp"

// 経路圧縮つきのポテンシャル付き Union-Find。群は ZMod の加法で、NeoLibrary の
// PotentializedUnionFind には数の型をそのまま渡す (加法の群として読む)。
struct Solver {
  PotentializedUnionFind<ZMod<998244353>> uf;

  explicit Solver(int n) : uf(n) {}

  int unite(int u, int v, i64 x) {
    return uf.unite(u, v, ZMod<998244353>(x)) != 2;
  }

  i64 diff(int u, int v) {
    const auto d = uf.diff(u, v);
    return d ? (i64)d->val() : -1;
  }
};
