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
 vector<int> to(64);
 for(int s= 0; s < 64; ++s) {
  int t= (s << 1) & 63;
  bool isok= true;
  if(!(s & 1) && !(s & 32)) isok= false;
  if(!(s & 2) && !(s & 16)) isok= false;
  if(!(s & 4) && !(s & 8)) isok= false;
  if(isok) t|= 1;
  to[s]= t;
 }
 FunctionalGraph g(to);
 long long N;
 in >> N;
 int K;
 in >> K;
 vector<long long> A(K);
 for(int i= 0; i < K; ++i) in >> A[i];
 int s= 63;
 long long cur= N;
 for(int i= K; i--;) {
  s= g.jump(s, cur - A[i]) & 62;
  cur= A[i];
 }
 s= g.jump(s, cur - 1);
 out << ((s & 1) ? "Yes" : "No") << '\n';
 return 0;
}
