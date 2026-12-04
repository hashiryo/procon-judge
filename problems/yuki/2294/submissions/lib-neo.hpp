#pragma once
#include "pj.hpp"
#include "neo/base/core/algebra/GF2p64.hpp"
#include "neo/base/ds/set/PotentializedUnionFind.hpp"

constexpr i64 MOD = 998244353;
constexpr int BITS = 30;

// 重みの型は GF(2^64) で、足し算が xor で逆元が自分自身なので、ポテンシャル付き
// Union-Find にそのまま載る。
//
// 成分ごとに「根からの xor の各ビットが立っている頂点の数」を持つ。全対の距離
// の和はビットごとに (立っている数) x (立っていない数) x 2^i。成分を繋ぐとき、
// 吸収される側の頂点は根の間の xor のぶんだけビットが反転する。
struct Solver {
  int n;
  PotentializedUnionFind<GF2p64> uf;
  vector<array<int, BITS>> cnt;

  explicit Solver(int n) : n(n), uf(n), cnt(n) {}

  void link(int x, int v, i64 w) {
    int a = uf.find(x), b = uf.find(v);
    int sa = uf.size(a), sb = uf.size(b);
    // 根 a と根 b の間の xor。まだ別の成分なので、potential の差で出す。
    GF2p64 d = uf.potential(v) - uf.potential(x) + GF2p64((u64)w);
    uf.unite(a, b, d);
    int root = uf.find(a);
    int other = root == a ? b : a;
    int other_size = root == a ? sb : sa;
    u64 dv = (u64)d;
    for (int i = 0; i < BITS; ++i)
      cnt[root][i] += (dv >> i) & 1 ? other_size - cnt[other][i] : cnt[other][i];
  }

  i64 dist(int u, int v) {
    if (!uf.same(u, v)) return -1;
    GF2p64 d = *uf.diff(u, v);
    return (i64)(u64)d;
  }

  i64 pair_sum(int v) {
    int r = uf.find(v), sz = uf.size(r);
    i64 ans = 0;
    for (int i = 0; i < BITS; ++i)
      ans = (ans + (i64)cnt[r][i] * (sz - cnt[r][i]) % MOD * ((i64)1 << i)) % MOD;
    return ans;
  }
};
