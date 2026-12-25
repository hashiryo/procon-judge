#include <iostream>
#include <vector>
#include "neo/base/core/geo/IncrementalConvexHull.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
Scanner in;
Printer out;
signed main() {
 int n;
 in >> n;
 vector<Point<int>> ps(n);
 for(int i= 0; i < n; ++i) in >> ps[i];
 bool isok= true;
 {
  IncrementalConvexHull<int> ch;
  for(int i= 0; i < n; ++i) isok&= ch.where(ps[i]) == -1, ch.insert(ps[i]);
 }
 {
  IncrementalConvexHull<int> ch;
  for(int i= n; i--;) isok&= ch.where(ps[i]) == -1, ch.insert(ps[i]);
 }
 out << (isok ? "Possible" : "Impossible") << '\n';
 return 0;
}
