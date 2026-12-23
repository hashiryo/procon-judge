#include <vector>
#include "neo/algo/compute/geo/manhattan_mst.hpp"
#include "neo/base/core/io/PrinterSimd.hpp"
#include "neo/base/core/io/ScannerSimd.hpp"
using namespace std;
signed main() {
 ScannerSimd in;
 PrinterSimd out;
 int n;
 in >> n;
 vector<Point<long long>> ps(n);
 in >> ps;
 const auto res= manhattan_mst(ps);
 out.print(res.weight);
 out.print_lines(res.edges);
 return 0;
}
