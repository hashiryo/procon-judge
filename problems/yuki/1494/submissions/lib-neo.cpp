// lib.cpp を NeoLibrary の Rerooting (木は辺の列で渡す) で書いたもの。値は長さ |S| + 1 の vector。
#include <algorithm>
#include <array>
#include <iostream>
#include <string>
#include <vector>
#include "neo/base/engine/tree/Rerooting.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int N;
 in >> N;
 string S;
 in >> S;
 int n= S.length();
 vector<array<int, 2>> es(N - 1);
 vector<char> c(N - 1);
 for(int i= 0; i < N - 1; ++i) in >> es[i][0] >> es[i][1] >> c[i], --es[i][0], --es[i][1];
 using Data= vector<int>;
 auto put_edge= [&](int, int e, Data d) {
  for(int i= n; i--;)
   if(S[i] == c[e]) d[i + 1]= max(d[i + 1], d[i] + 1);
  for(int i= 0; i < n; ++i) d[i + 1]= max(d[i + 1], d[i]);
  return d;
 };
 auto op= [&](Data l, const Data& r) {
  for(int i= 0; i <= n; ++i) l[i]= max(l[i], r[i]);
  return l;
 };
 auto put_vertex= [&](int, const Data& d) { return d; };
 int ans= 0;
 for(const auto& v: Rerooting<Data>(N, es, put_edge, op, Data(n + 1, 0), put_vertex)) ans= max(ans, v[n]);
 out << ans << '\n';
 return 0;
}
