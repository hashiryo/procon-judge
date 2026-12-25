#include <iostream>
#include <vector>
#include "neo/base/ds/range/SortedPerBucket.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int N, Q;
 in >> N >> Q;
 vector<long long> a(N);
 for(int i= 0; i < N; i++) in >> a[i];
 SortedPerBucket<long long, 100> sqrtdc(a);
 while(Q--) {
  int op, l, r;
  long long x;
  in >> op >> l >> r >> x;
  l--;
  if(op == 4) {
   long long y;
   in >> y;
   out << sqrtdc.count(l, r, x, y + 1) << '\n';
  } else {
   if(op == 1) sqrtdc.chmin(l, r, x);
   if(op == 2) sqrtdc.chmax(l, r, x);
   if(op == 3) sqrtdc.add(l, r, x);
  }
 }
 return 0;
}
