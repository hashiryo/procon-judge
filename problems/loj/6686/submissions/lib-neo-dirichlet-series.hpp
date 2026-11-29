#pragma once
#include "common.hpp"
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/nt/DirichletSeries.hpp"

// Dirichlet 級数。中身は今の Library の版 (lib-dirichlet-series.hpp) と同じで、剰余を ZMod にしたもの。
// gcd の和を約数関数の形に開いて、恒等関数と 2 乗の級数の積と商の係数の和で出す。O(N^(2/3) log^(1/3) N)。
struct Solver {
  u128 n;
  i64 ans = 0;

  explicit Solver(u128 n) : n(n) {}

  void run() {
    using Mint = ZMod<998244353>;
    Split s = split(n);
    const uint64_t r = s.r;
    Mint sum = Mint(s.tail.val());
    auto zeta = get_1<Mint>(r), id = get_Id<Mint>(r), id2 = get_Id2<Mint>(r);
    sum += (id2.square() / id).sum() * 3;
    sum += (id.square() / zeta).sum() * 3;
    sum += id.sum();
    ans = sum.val();
  }

  i64 answer() const { return ans; }
};
