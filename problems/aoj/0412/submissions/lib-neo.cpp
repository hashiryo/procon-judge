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
 IncrementalConvexHull<__int128_t> ch;
 for(int i= 0; i < N; ++i) {
  long long x, y;
  in >> x >> y;
  ch.insert({x * 10000, y * 10000});
 }
 int Q;
 in >> Q;
 while(Q--) {
  long long x, y;
  in >> x >> y;
  out << (ch.where({x * 9999, y * 9999}) == 1) << '\n';
 }
 return 0;
}
