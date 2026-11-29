#pragma once
#include "common.hpp"
#include "_shared/uf/undo_psize.hpp"

// 2N 頂点に倍化する手。親と大きさを別の配列に持ち、履歴は子にした根の番号 1 語だけ。
struct Solver {
 int n0, comps;
 bool ok= true;
 uf::UndoUFPSize u;
 vector<i64> pw;

 explicit Solver(int n): n0(n), comps(n), u(n + n), pw(pow2_table(n)) {}

 i64 same(int a, int b) {
  comps-= u.unite(a, b);
  u.unite(a + n0, b + n0);
  ok&= u.root(a) != u.root(a + n0);
  return count();
 }
 i64 differ(int a, int b) {
  comps-= u.unite(a, b + n0);
  u.unite(a + n0, b);
  ok&= u.root(a) != u.root(a + n0);
  return count();
 }
 i64 reset() {
  u.rollback(0);
  comps= n0, ok= true;
  return count();
 }
 i64 count() const { return ok ? pw[comps] : 0; }
};
