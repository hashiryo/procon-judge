#pragma once
// neo の DirichletSeriesQuotient で、Q_N 上の累積和から f の Dirichlet 逆元の累積和を求める。
#include "common.hpp"
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/nt/DirichletSeriesQuotient.hpp"

struct Solver {
  u64 n;
  vector<u32> F;
  Quotients q;
  vector<u32> H;

  Solver(u64 n_, vector<u32> f) : n(n_), F(std::move(f)), q(make_quotients(n_)) {}

  void run() {
    using Z = ZMod<DC_MOD>;
    using DS = DirichletSeriesQuotient<Z>;
    CumSumQuotient<Z> cf(n);
    for (size_t i = 0; i < q.len(); ++i) cf[q.value(i)] = Z(F[i]);
    const DS h = DS(std::move(cf)).inv();
    H.resize(q.len());
    for (size_t i = 0; i < q.len(); ++i) H[i] = h.sum(q.value(i)).val();
  }
  const vector<u32> &answer() const { return H; }
};
