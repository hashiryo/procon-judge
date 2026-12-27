#pragma once
#include "pj.hpp"
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/ds/tree/PathProduct.hpp"

// NeoLibrary の PathProduct の、重い型のときの道を、1 次関数で使う。軽い型の道 (lib-neo) とどちらが速いかを比べる。
struct Solver {
  using Z = ZMod<998244353>;
  // 1 次関数 a x + b。写しのコンストラクタを自分で書くと、PathProduct は写しに手間のかかる型とみなし、道の上の節の番地を先に集めてから畳む。
  struct F {
    Z a, b;
    F(Z a, Z b) : a(a), b(b) {}
    F(const F &o) : a(o.a), b(o.b) {}
    F &operator=(const F &o) { return a = o.a, b = o.b, *this; }
  };
  struct M {
    using T = F;
    static T ti() { return {Z(1), Z(0)}; }
    static T op(const T &f, const T &g) { return {f.a * g.a, f.b * g.a + g.b}; }
    static Z eval(const T &f, Z x) { return f.a * x + f.b; }
  };
  PathProduct<M> pp;
  static vector<F> init(const vector<array<i64, 2>> &f) {
    vector<F> v;
    for (auto [a, b] : f) v.push_back({Z(a), Z(b)});
    return v;
  }
  Solver(int n, const vector<array<i64, 2>> &f, const vector<array<int, 2>> &edges) : pp(Tree(n, edges), init(f)) {}
  void set(int p, i64 c, i64 d) { pp.set(p, {Z(c), Z(d)}); }
  i64 composite(int u, int v, i64 x) { return M::eval(pp.prod(u, v), Z(x)).val(); }
};
