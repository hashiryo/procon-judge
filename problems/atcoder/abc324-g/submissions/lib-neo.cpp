#include <iostream>
#include <vector>
#include <array>
#include "neo/base/ds/range/WaveletMatrix.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int N;
 in >> N;
 vector<int> A(N);
 for(int i= 0; i < N; ++i) in >> A[i], --A[i];
 WaveletMatrix wm(A);
 vector<array<int, 4>> dat;
 dat.push_back({0, N, 0, N});
 int Q;
 in >> Q;
 while(Q--) {
  int t, s, x;
  in >> t >> s >> x;
  auto [l, r, u, d]= dat[s];
  if(t == 1) {
   if(wm.count(l, r, u, d) <= x) dat.push_back({0, 0, 0, 0});
   else {
    int ok= r, ng= l - 1;
    while(ok - ng > 1) {
     int m= (ok + ng) / 2;
     (wm.count(l, m, u, d) >= x ? ok : ng)= m;
    }
    dat[s]= {l, ok, u, d}, dat.push_back({ok, r, u, d});
   }
  } else {
   if(--x; d <= x) dat.push_back({0, 0, 0, 0});
   else if(x < u) dat[s]= {0, 0, 0, 0}, dat.push_back({l, r, u, d});
   else dat[s]= {l, r, u, x + 1}, dat.push_back({l, r, x + 1, d});
  }
  {
   auto [l, r, u, d]= dat.back();
   out << wm.count(l, r, u, d) << '\n';
  }
 }
 return 0;
}
