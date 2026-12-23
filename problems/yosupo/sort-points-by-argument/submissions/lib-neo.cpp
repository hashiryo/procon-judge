#include <vector>
#include "neo/base/core/geo/angle.hpp"
#include "neo/base/core/io/PrinterSimd.hpp"
#include "neo/base/core/io/ScannerSimd.hpp"
using namespace std;
signed main() {
 ScannerSimd in;
 PrinterSimd out;
 int N;
 in >> N;
 vector<Point<int>> ps(N);
 in >> ps;
 sort_by_angle(ps);
 out.print_lines(ps);
 return 0;
}
