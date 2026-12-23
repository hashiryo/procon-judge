#include <vector>
#include "neo/algo/compute/geo/all_furthest_neighbors.hpp"
#include "neo/base/core/io/PrinterSimd.hpp"
#include "neo/base/core/io/ScannerSimd.hpp"
using namespace std;
signed main() {
 ScannerSimd in;
 PrinterSimd out;
 int T;
 in >> T;
 while(T--) {
  int n;
  in >> n;
  vector<Point<long long>> p(n);
  in >> p;
  out.print(all_furthest_neighbors(p));
 }
 return 0;
}
