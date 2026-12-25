// lib.cpp を NeoLibrary の FunctionalGraph と ZMod で書いたもの。頂点ごとに道の区間へ回数を掛けた値を差分の列で足し、位置の順の
// 累積和にする。
#include <iostream>
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/ds/tree/FunctionalGraph.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 using Mint= ZMod<998244353>;
 int N;
 long long K;
 in >> N >> K;
 vector<int> A(N), B(N);
 for(int i= 0; i < N; ++i) in >> A[i], --A[i];
 for(int i= 0; i < N; ++i) in >> B[i];
 FunctionalGraph g(A);
 vector<Mint> sum(N + 1);
 for(int i= N; i--;) {
  g.path(i, K, [&](int l, int r, long long c) {
   const Mint x= Mint(c) * Mint(B[i]);
   sum[l]+= x, sum[r]-= x;
  });
 }
 for(int i= 0; i < N; ++i) sum[i + 1]+= sum[i];
 for(int i= N; i--;) sum[g.to_seq(i)]-= Mint(B[i]);
 Mint iv= Mint(1) / Mint(K);
 for(int i= 0; i < N; ++i) out << sum[g.to_seq(i)] * iv << " \n"[i + 1 == N];
 return 0;
}
