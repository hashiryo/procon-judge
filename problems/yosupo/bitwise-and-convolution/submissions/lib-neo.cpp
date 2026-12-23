#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/io/PrinterSimd.hpp"
#include "neo/base/core/io/ScannerSimd.hpp"
#include "neo/base/core/set_fps/zeta.hpp"
using namespace std;
signed main() {
 ScannerSimd in;
 PrinterSimd out;
 using Z= ZMod<998244353>;
 int N;
 in >> N;
 vector<Z> a(1 << N), b(1 << N);
 in >> a >> b;
 out.print(sps::and_convolve(a, b));
 return 0;
}
