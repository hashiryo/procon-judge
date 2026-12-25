// https://yukicoder.me/problems/no/310
// 線形写像の行列式 (NeoLibrary の linear_map_det で書いた写し)
#include <algorithm>
#include <iostream>
#include <vector>
#include "neo/algo/compute/linalg/MinimalPolynomial.hpp"
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/nt/factorial.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner scanner;
Printer printer;
signed main() {
 using Mint= ZMod<1000000007>;
 using Vec= vector<Mint>;
 Factorial<Mint> F;
 int N, M;
 scanner >> N >> M;
 vector<int> in(N, N), out(N, N), A(M), B(M);
 for(int i= 0; i < M; ++i) scanner >> A[i] >> B[i], --out[--A[i]], --in[--B[i]];
 vector<int> V;
 for(int i= 0; i < N; ++i)
  if(in[i] > 0 || out[i] > 0) V.push_back(i);
 int n= V.size();
 if(n == 0) return printer << 1 << '\n', 0;
 for(int i= 0; i < M; ++i) {
  A[i]= lower_bound(V.begin(), V.end(), A[i]) - V.begin();
  B[i]= lower_bound(V.begin(), V.end(), B[i]) - V.begin();
 }
 int s= -1, t= -1;
 for(int i= 0; i < n; ++i) {
  int v= V[i];
  int tmp= in[v] - out[v];
  if(abs(tmp) > 1) {
   s= -2;
  } else if(tmp == 1) {
   if(s == -1) s= i;
   else s= -2;
  } else if(tmp == -1) {
   if(t == -1) t= i;
   else s= -2;
  }
 }
 if(s == -2) return printer << 0 << '\n', 0;
 Mint ans= s == -1 ? N * N - M : 1;
 if(s != -1) ++in[V[t]], ++out[V[s]];
 auto f= [&](const Vec& v) {
  Mint sum= 0;
  for(int i= n - 1; i--;) sum+= v[i];
  Vec ret(n - 1, -sum);
  for(int i= n - 1; i--;) ret[i]+= v[i] * n;
  for(int i= 0; i < M; ++i)
   if(B[i] < n - 1) {
    ret[B[i]]-= v[B[i]];
    if(A[i] < n - 1) ret[B[i]]+= v[A[i]];
   }
  if(s != -1 && t < n - 1) {
   ret[t]+= v[t];
   if(s < n - 1) ret[t]-= v[s];
  }
  return ret;
 };
 ans*= linear_map_det<Mint>(f, n - 1);
 for(int i= 0; i < n; ++i) ans*= F.fact(in[V[i]] - 1);
 printer << ans << '\n';
 return 0;
}
