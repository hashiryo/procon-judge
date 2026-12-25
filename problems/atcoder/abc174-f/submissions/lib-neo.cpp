#include <iostream>
#include <vector>
#include "neo/base/ds/range/RangeCountDistinct.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int N, Q;
 in >> N >> Q;
 vector<int> c(N);
 for(int i= 0; i < N; i++) in >> c[i];
 RangeCountDistinct dq(c);
 while(Q--) {
  int l, r;
  in >> l >> r, l--;
  out << dq.query(l, r) << '\n';
 }
 return 0;
}
