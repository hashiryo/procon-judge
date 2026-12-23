#include <vector>
#include "neo/algo/compute/geo/convex_layers.hpp"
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
 out.print_lines(convex_layers(ps));
 return 0;
}
