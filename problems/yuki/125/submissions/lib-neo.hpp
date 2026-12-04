#pragma once
#include <numeric>
#include "pj.hpp"
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/nt/ArrayOnDivisors.hpp"
#include "neo/base/core/nt/factorial.hpp"

// lib-totient.hpp の ModInt、FactorialPrecalculation、ArrayOnDivisors を NeoLibrary の ZMod、Factorial、
// ArrayOnDivisors に替えたもの。バーンサイドの補題で、約数 d ごとに周期 d で並べる多項係数に phi(d) を掛けて
// 足し、全体の枚数で割る。
struct Solver {
  vector<i64> c;
  i64 ans = 0;

  explicit Solver(const vector<i64> &c) : c(c) {}

  void run() {
    using Mint = ZMod<1000000007>;
    Factorial<Mint> F;
    int tot = 0, g = 0;
    for (i64 v : c) tot += (int)v, g = std::gcd(g, (int)v);
    Mint sum = 0;
    ArrayOnDivisors<int, Mint> a(g);
    a.set_totient();
    for (auto [d, phi] : a) {
      Mint tmp = F.fact(tot / d);
      for (i64 v : c) tmp *= F.finv((int)v / d);
      tmp *= phi;
      sum += tmp;
    }
    sum /= tot;
    ans = sum.val();
  }

  i64 answer() const { return ans; }
};
