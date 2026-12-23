#include <algorithm>
#include <vector>
#include "neo/algo/compute/geo/euclidean_mst.hpp"
#include "neo/base/core/io/PrinterSimd.hpp"
#include "neo/base/core/io/ScannerSimd.hpp"
using namespace std;
signed main() {
 ScannerSimd in;
 PrinterSimd out;
 int N;
 in >> N;
 vector<Point<long long>> ps(N);
 in >> ps;
 auto es= euclidean_mst(ps);
 for(auto& [u, v]: es)
  if(u > v) swap(u, v);
 sort(es.begin(), es.end());
 out.print_lines(es);
 return 0;
}
