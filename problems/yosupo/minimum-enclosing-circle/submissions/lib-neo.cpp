#include <vector>
#include "neo/algo/compute/geo/min_enclosing_circle.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/ScannerSimd.hpp"
using namespace std;
signed main() {
 ScannerSimd in;
 Printer out;
 int N;
 in >> N;
 vector<Point<long long>> ps(N);
 in >> ps;
 auto s= min_enclosing_circle(ps);
 for(int i= 0; i < N; ++i) out << (s.side(ps[i]) == 0 ? '1' : '0');
 out << '\n';
 return 0;
}
