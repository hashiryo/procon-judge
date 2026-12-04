#pragma once
// NeoLibrary の fps::inv と畳み込み (neo/base/core/poly/fps.hpp) で交代順列の数を出す。
// 今の Library の lib-sequences.hpp (mylib/fft/sequences.hpp の alternating_permutation) と同じ算法:
// sec + tan の係数を (1 + Σ_odd ±x^i/i!) / (Σ_even ±x^i/i!) で作り、i! を掛ける。
#include <vector>
#include "pj.hpp"
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/convolve.hpp"
#include "neo/base/core/convolve/ntt.hpp"
#include "neo/base/core/nt/factorial.hpp"
#include "neo/base/core/poly/fps.hpp"

struct Solver {
 using Mint= ZMod<1012924417>;

 int n;
 i64 ans= 0;

 explicit Solver(int n): n(n) {}

 void run() {
  Factorial<Mint> fac(n + 1);
  vector<Mint> c(n + 1), s(n + 1);
  for(int i= 0; i <= n; ++i) {
   Mint f= fac.finv(i);
   if((i & 3) == 0) c[i]= f;
   else if((i & 3) == 2) c[i]= -f;
   else if((i & 3) == 1) s[i]= f;
   else s[i]= -f;
  }
  s[0]+= 1;
  auto ic= fps::inv(c, n + 1);
  auto f= convolve_range(ic, s, 0, n + 1);
  Mint fact= 1;
  for(int i= 1; i <= n; fact*= ++i) f[i]*= fact;
  ans= (f[n] * 2).val();
 }

 i64 answer() const { return ans; }
};
