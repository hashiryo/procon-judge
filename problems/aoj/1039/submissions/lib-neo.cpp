#include <cassert>
#include <cmath>
#include <iostream>
#include "neo/base/core/geo/Point.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 using R= long double;
 for(int N, M; in >> N >> M && N;) {
  Point<R> D[N];
  R V[N];
  for(int i= 0; i < N; ++i) in >> D[i] >> V[i];
  int ans[N];
  fill_n(ans, N, 0);
  while(M--) {
   Point<R> FP, FV;
   in >> FP >> FV;
   Point<R> v[N];
   R t[N], mn= 1e18, FV2= norm2(FV);
   fill_n(t, N, -1);
   int id= -1;
   for(int i= N; i--;) {
    if(FP == D[i]) {
     mn= t[i]= 0, id= i;
     break;
    }
    R a= FV2 - V[i] * V[i], b= dot(FP - D[i], FV), c= norm2(FP - D[i]);
    if(sgn(a) == 0) {
     if(sgn(b) != 0) t[i]= -c / (2 * b);
    } else {
     b/= a, c/= a;
     R D= b * b - c;
     if(D >= 0) {
      D= sqrt(D);
      if(-b + D >= 0) t[i]= -b + D;
      if(-b - D >= 0) t[i]= -b - D;
     }
    }
    if(t[i] >= 0) {
     if(mn > t[i]) mn= t[i], id= i;
     v[i]= FP + t[i] * FV - D[i], v[i]/= sqrt((long double)norm2(v[i]));
    }
   }
   assert(id != -1);
   ++ans[id];
   for(int i= N; i--;) {
    if(t[i] < 0) continue;
    D[i]+= mn * V[i] * v[i];
   }
  }
  for(int i= 0; i < N; ++i) out << ans[i] << " \n"[i == N - 1];
 }
 return 0;
}
