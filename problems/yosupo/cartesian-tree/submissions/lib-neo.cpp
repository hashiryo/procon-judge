#include <vector>
#include "neo/base/core/io/PrinterSimd.hpp"
#include "neo/base/core/io/ScannerSimd.hpp"
#include "neo/base/ds/tree/CartesianTree.hpp"
using namespace std;
signed main() {
 ScannerSimd in;
 PrinterSimd out;
 int N;
 in >> N;
 vector<int> a(N), p(N);
 in >> a;
 CartesianTree ct(a);
 for(int i= 0; i < N; ++i) p[i]= ct.parent(i) == -1 ? i : ct.parent(i);
 out.print(p);
 return 0;
}
