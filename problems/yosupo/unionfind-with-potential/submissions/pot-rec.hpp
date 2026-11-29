#pragma once
#include "common.hpp"
#include "_shared/uf/pot_rec.hpp"

// 経路圧縮を再帰で書き、親と親への相対ポテンシャルを別の配列に持つ核。
struct AddGroup {
 using T= Mint;
 using commute= void;
 static T ti() { return T(0); }
 static T op(const T& a, const T& b) { return a + b; }
 static T inv(const T& a) { return -a; }
};

struct Solver {
 uf::PotUFRec<AddGroup> u;

 explicit Solver(int n): u(n) {}

 int unite(int u_, int v_, i64 x) { return u.unite(u_, v_, Mint(x)); }

 i64 diff(int u_, int v_) {
  Mint r;
  return u.diff(u_, v_, r) ? (i64)r.val() : -1;
 }
};
