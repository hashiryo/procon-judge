// lib.cpp を NeoLibrary の FunctionalGraph で書いたもの。
#include <iostream>
#include <vector>
#include "neo/base/ds/tree/FunctionalGraph.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int N, K;
 in >> N >> K;
 vector<long long> A(N);
 for(int i= 0; i < N; ++i) in >> A[i];
 vector<long long> sum(N + N + 1);
 sum[0]= 0;
 for(int i= 0; i < N + N; ++i) sum[i + 1]= sum[i] + A[i % N];
 long long ok= 0, ng= 1ll << 50;
 vector<int> to(N + N + 1);
 while(ng - ok > 1) {
  long long x= (ng + ok) / 2;
  for(int i= 0, j= 0; i < N + N + 1; ++i) {
   while(j < N + N && sum[j] - sum[i] < x) ++j;
   to[i]= j;
  }
  FunctionalGraph g(to);
  bool isok= false;
  for(int i= 0; i < N; ++i) isok|= (g.jump(i, K) <= i + N);
  (isok ? ok : ng)= x;
 }
 out << ok << '\n';
 return 0;
}
