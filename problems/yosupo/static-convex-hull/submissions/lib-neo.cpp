#include <vector>
#include "neo/base/core/geo/Convex.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/ScannerSimd.hpp"
using namespace std;
signed main() {
 ScannerSimd in;
 Printer out;
 int T;
 in >> T;
 while(T--) {
  int N;
  in >> N;
  vector<Point<int>> ps(N);
  in >> ps;
  Convex ch(ps);
  out.print(ch.size());
  for(const auto& p: ch) out.print(p);
 }
 return 0;
}
