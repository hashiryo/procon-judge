#pragma once
#include "common.hpp"
#include "_shared/uf/undo_pot_lean.hpp"

// N 頂点に xor のポテンシャルを載せる手 (履歴 2 語) で、矛盾したらリセットまで Union-Find を触らない形。
// 矛盾したあとは答えが 0 のままなので、リセットまでの問いは成分数を数えるだけでよい。
struct XorGroup {
 using T= unsigned char;
 using commute= void;
 static T ti() { return 0; }
 static T op(T a, T b) { return a ^ b; }
 static T inv(T a) { return a; }
};

struct Solver {
 int n0, comps;
 bool ok= true;
 uf::UndoPotLean<XorGroup> u;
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
 i64 add(int a, int b, unsigned char w) {
  if(!ok) return 0;
  const int r= u.unite(a, b, w);
  comps-= (r == 0);
  ok&= (r != 2);
  return ok ? pw[comps] : 0;
 }
};
