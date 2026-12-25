#include <iostream>
#include "neo/base/core/geo/IncrementalConvexHull.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int N;
 in >> N;
 IncrementalConvexHull<int> ch;
 for(int i= 0; i < N; ++i) {
  Point<int> p;
  in >> p;
  ch.insert(p);
 }
 int Q;
 in >> Q;
 while(Q--) {
  Point<int> p;
  in >> p;
  int ans= ch.where(p);
  out << (ans > 0 ? "IN" : ans < 0 ? "OUT" : "ON") << '\n';
 }
 return 0;
}
