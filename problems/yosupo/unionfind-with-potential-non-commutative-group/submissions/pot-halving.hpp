#pragma once
#include "common.hpp"
#include "_shared/uf/pot_halving.hpp"

// 経路圧縮の代わりに、根まで辿りながら各頂点を祖父に繋ぎ替える核 (path splitting)。
// 群は既存の提出と同じ 2 次の特殊線形群 (Algebra<SL2>) で、積は +、逆元は - で書ける。
struct MatGroup {
 using T= G;
 static T ti() { return T(); }
 static T op(const T& a, const T& b) { return a + b; }
 static T inv(const T& a) { return -a; }
};

struct Solver {
 uf::PotUFHalving<MatGroup> u;
 G buf;  // diff の結果を受ける。毎回作ると行列の確保が要るので使い回す。

 explicit Solver(int n): u(n) {}

 int unite(int u_, int v_, const array<i64, 4> &x) { return u.unite(u_, v_, to_mat(x)); }

 bool diff(int u_, int v_, array<i64, 4> &out) {
  if(!u.diff(u_, v_, buf)) return false;
  from_mat(buf.x, out);
  return true;
 }
};
