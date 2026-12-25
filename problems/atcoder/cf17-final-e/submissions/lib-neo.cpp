// https://atcoder.jp/contests/cf17-final/tasks/cf17_final_e
// lib.cpp の ModInt と incidence_matrix_equation を NeoLibrary の ZMod と incidence_matrix_equation にした。
// 法 26 は ZMod の 2^30 未満の制約に収まる。
#include <iostream>
#include <string>
#include <vector>
#include "neo/algo/compute/graph/incidence_matrix_equation.hpp"
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/graph/EdgeList.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 using Mint= ZMod<26>;
 string S;
 in >> S;
 int N, M= S.length() + 1;
 in >> N;
 const int n= (M + 1) / 2;
 EdgeList g(n);
 for(int i= 0; i < N; i++) {
  int L, R;
  in >> L >> R;
  --L;
  if(2 * L >= M) L= M - 1 - L;
  if(2 * R >= M) R= M - 1 - R;
  g.add_edge(L, R);
 }
 vector<Mint> b(n);
 b[0]= S[0] - S.back();
 for(int i= 1; i < M / 2; ++i) b[i]= (S[i] - S[i - 1]) + (S[M - 1 - i] - S[M - 2 - i]);
 if(M & 1) b[M / 2]= S[M / 2] - S[M / 2 - 1];
 out << (incidence_matrix_equation(g.n, g.es, b).empty() ? "NO" : "YES") << '\n';
 return 0;
}
