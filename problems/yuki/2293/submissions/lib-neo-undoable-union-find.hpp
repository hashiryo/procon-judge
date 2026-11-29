#pragma once
#include "common.hpp"
#include "neo/base/ds/set/UndoablePotentializedUnionFind.hpp"

// N 頂点に xor のポテンシャルを載せる手。履歴は {子, 合併前の親} の 2 語だけで、
// unite の回数も合併前の重みも積まない。頂点を 2 倍にする手と比べて、1 つの
// 制約で unite が 1 回で済む。
struct XorGroup {
  using T = unsigned char;  // vector<bool> を避ける
  static T ti() { return 0; }
  static T op(const T &a, const T &b) { return a ^ b; }
  static T inv(const T &a) { return a; }
};

struct Solver {
  int n0, comps;
  bool ok = true;
  UndoablePotentializedUnionFind<XorGroup> uf;
  vector<i64> pw;

  explicit Solver(int n) : n0(n), comps(n), uf(n), pw(pow2_table(n)) {}

  i64 same(int u, int v) { return add(u, v, 0); }
  i64 differ(int u, int v) { return add(u, v, 1); }

  i64 reset() {
    uf.rollback(0);
    comps = n0, ok = true;
    return count();
  }

  i64 count() const { return ok ? pw[comps] : 0; }

  // unite の戻り値は 0 = 合併、1 = 成り立っていた、2 = 矛盾。
  i64 add(int u, int v, unsigned char w) {
    const int r = uf.unite(u, v, w);
    comps -= (r == 0);
    ok &= (r != 2);
    return count();
  }
};
