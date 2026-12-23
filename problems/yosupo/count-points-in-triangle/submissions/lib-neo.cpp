#include <array>
#include <vector>
#include "neo/algo/compute/geo/count_points_in_triangle.hpp"
#include "neo/base/core/io/PrinterSimd.hpp"
#include "neo/base/core/io/ScannerSimd.hpp"
using namespace std;
signed main() {
 ScannerSimd in;
 PrinterSimd out;
 int N, M, Q;
 in >> N;
 vector<Point<long long>> A(N);
 in >> A >> M;
 vector<Point<long long>> B(M);
 in >> B >> Q;
 vector<array<int, 3>> qs(Q);
 in >> qs;
 out.print_lines(count_points_in_triangle(A, B, qs));
 return 0;
}
