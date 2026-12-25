#include <iostream>
#include <vector>
#include "neo/base/ds/range/SortedPerBucket.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int T;
 bool first= true;
 for(in >> T; T--;) {
  int N;
  in >> N;
  vector<int> a(N);
  for(int i= 0; i < N; i++) in >> a[i];
  SortedPerBucket<int, 50> sqrtdc(a);
  int Q;
  in >> Q;
  while(Q--) {
   int type;
   in >> type;
   if(type) {
    int x, k;
    in >> x >> k, x--;
    sqrtdc.set(x, k);
   } else {
    int x, y, k;
    in >> x >> y >> k, x--;
    int ok= 0, ng= 1010;
    while(abs(ok - ng) > 1) {
     int t= (ok + ng) / 2;
     (sqrtdc.count(x, y, t) < k ? ok : ng)= t;
    }
    if(!first) out << '\n';
    first= false;
    out << ok;
   }
  }
 }
 return 0;
}
