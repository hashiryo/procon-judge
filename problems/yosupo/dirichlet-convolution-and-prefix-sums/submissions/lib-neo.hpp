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
    // F[i] は商の昇順。表の並びは、K 以下がその値の位置、N / z が K + z の位置。
    const size_t K = cf.K, m = q.len();
    for (size_t i = 0; i < K; ++i) cf.X[i + 1] = Z(F[i]), cg.X[i + 1] = Z(G[i]);
    for (size_t i = K; i < m; ++i) cf.X[K + m - i] = Z(F[i]), cg.X[K + m - i] = Z(G[i]);
    const DS h = DS(std::move(cf)) * DS(std::move(cg));
    H.resize(m);
    for (size_t i = 0; i < K; ++i) H[i] = h.c.X[i + 1].val();
    for (size_t i = K; i < m; ++i) H[i] = h.c.X[K + m - i].val();
  }
  const vector<u32> &answer() const { return H; }
};
