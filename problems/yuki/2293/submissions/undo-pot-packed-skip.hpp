#pragma once
#include "common.hpp"
#include "_shared/uf/undo_pot_packed.hpp"

// N 頂点に xor のポテンシャルを載せる手 (親と xor を 1 つの int に詰め、履歴 1 語) で、
// 矛盾したらリセットまで Union-Find を触らない形。
struct Solver {
 int n0, comps;
 bool ok= true;
 uf::UndoPotXor u;
 vector<i64> pw;

 explicit Solver(int n): n0(n), comps(n), u(n), pw(pow2_table(n)) {}

 i64 same(int a, int b) { return add(a, b, 0); }
 i64 differ(int a, int b) { return add(a, b, 1); }
 i64 reset() {
  u.rollback(0);
  comps= n0, ok= true;
  return count();
 }
 i64 count() const { return ok ? pw[comps] : 0; }

 // unite の戻り値は 0 = 合併、1 = 成り立っていた、2 = 矛盾。
 i64 add(int a, int b, int w) {
  if(!ok) return 0;
  const int r= u.unite(a, b, w);
  comps-= (r == 0);
  ok&= (r != 2);
  return ok ? pw[comps] : 0;
 }
};
