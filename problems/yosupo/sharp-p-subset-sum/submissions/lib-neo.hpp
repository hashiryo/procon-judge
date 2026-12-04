#pragma once
// NeoLibrary の fps::exp (neo/base/core/poly/fps.hpp) で #_p Subset Sum を解く。
// 今の Library の lib-fps-exp.hpp (mylib/fft/fps_exp.hpp) と同じ算法:
// log(1 + x^v)^(c_v) = c_v Σ_j (-1)^(j+1) x^(v j) / j を足してから exp を取る。
#include <vector>
#include "pj.hpp"
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/ntt.hpp"
#include "neo/base/core/nt/factorial.hpp"
#include "neo/base/core/poly/fps.hpp"

struct Solver {
 using Mint= ZMod<998244353>;

 int t;
 vector<i64> s;
 vector<i64> b;

 Solver(int t, const vector<i64>& s): t(t), s(s) {}

 void run() {
  vector<int> c(t + 1, 0);
  for(i64 v: s) ++c[(int)v];
  Factorial<Mint> fac(t + 1);
  vector<Mint> a(t + 1);
  for(int v= 1; v <= t; ++v)
   if(c[v])
    for(int j= 1; (i64)j * v <= t; ++j) {
     Mint x= Mint(c[v]) * fac.inv(j);
     a[j * v]+= (j & 1) ? x : -x;
    }
  auto r= fps::exp(a, t + 1);
  b.resize(t + 1);
  for(int i= 0; i <= t; ++i) b[i]= r[i].val();
 }

 vector<i64> answer() const {
  vector<i64> r(t);
  for(int i= 1; i <= t; ++i) r[i - 1]= b[i];
  return r;
 }
};
