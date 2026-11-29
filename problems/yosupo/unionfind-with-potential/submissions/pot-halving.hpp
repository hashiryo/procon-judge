#pragma once
#include "common.hpp"
#include "_shared/uf/pot_halving.hpp"

// 経路圧縮の代わりに、根まで辿りながら各頂点を祖父に繋ぎ替える核 (path splitting)。
struct AddGroup {
 using T= Mint;
 using commute= void;
 static T ti() { return T(0); }
 static T op(const T& a, const T& b) { return a + b; }
 static T inv(const T& a) { return -a; }
};

struct Solver {
 uf::PotUFHalving<AddGroup> u;

 explicit Solver(int n): u(n) {}

 int unite(int u_, int v_, i64 x) { return u.unite(u_, v_, Mint(x)); }

 i64 diff(int u_, int v_) {
  Mint r;
  return u.diff(u_, v_, r) ? (i64)r.val() : -1;
 }
};
