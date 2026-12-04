#pragma once
#include "common.hpp"
#include "neo/base/ds/set/PotentializedUnionFind.hpp"

// xor を重みに持つポテンシャル付き Union-Find の、NeoLibrary の経路圧縮つきの型。
struct Solver {
  int n;
  vector<array<i64, 3>> claims;
  PotentializedUnionFind<bool> uf;
  i64 ans = 0;

  Solver(int n, const vector<array<i64, 3>> &claims)
      : n(n), claims(claims), uf(n) {}

  void run() {
    for (auto &[a, b, c] : claims)
      if (uf.unite((int)a, (int)b, (bool)c) == 2) return;  // 矛盾。ans は 0 のまま
    ans = 1;
    for (int i = 0; i < n; ++i)
      if (uf.find(i) == i) ans = ans * 2 % MOD;
  }

  i64 answer() const { return ans; }
};
