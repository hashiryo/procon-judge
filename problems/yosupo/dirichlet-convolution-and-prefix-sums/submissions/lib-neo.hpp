#pragma once
// neo の DirichletSeriesQuotient で、Q_N 上の累積和から h = f * g の累積和を求める。
#include "common.hpp"
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/nt/DirichletSeriesQuotient.hpp"

struct Solver {
  u64 n;
  vector<u32> F, G;
  Quotients q;
  vector<u32> H;

  Solver(u64 n_, vector<u32> f, vector<u32> g)
      : n(n_), F(std::move(f)), G(std::move(g)), q(make_quotients(n_)) {}

  void run() {
    using Z = ZMod<DC_MOD>;
    using DS = DirichletSeriesQuotient<Z>;
    CumSumQuotient<Z> cf(n), cg(n);
    for (size_t i = 0; i < q.len(); ++i) cf[q.value(i)] = Z(F[i]), cg[q.value(i)] = Z(G[i]);
    const DS h = DS(std::move(cf)) * DS(std::move(cg));
    H.resize(q.len());
    for (size_t i = 0; i < q.len(); ++i) H[i] = h.sum(q.value(i)).val();
  }
  const vector<u32> &answer() const { return H; }
};
