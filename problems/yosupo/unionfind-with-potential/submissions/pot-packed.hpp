#pragma once
#include "common.hpp"
#include "_shared/uf/pot_packed.hpp"

// 親と親への相対ポテンシャルを 1 つの配列の要素にまとめる核。経路圧縮は再帰。
struct AddGroup {
 using T= Mint;
 using commute= void;
 static T ti() { return T(0); }
 static T op(const T& a, const T& b) { return a + b; }
 static T inv(const T& a) { return -a; }
};

struct Solver {
 uf::PotUFPacked<AddGroup> u;

 explicit Solver(int n): u(n) {}

 int unite(int u_, int v_, i64 x) { return u.unite(u_, v_, Mint(x)); }

 i64 diff(int u_, int v_) {
  Mint r;
  return u.diff(u_, v_, r) ? (i64)r.val() : -1;
 }
};
