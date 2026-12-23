#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/io/PrinterSimd.hpp"
#include "neo/base/core/io/ScannerSimd.hpp"
#include "neo/base/core/nt/divisor_transform.hpp"
using namespace std;
signed main() {
 ScannerSimd in;
 PrinterSimd out;
 using Mint= ZMod<998244353>;
 int N;
 in >> N;
 vector<Mint> a(N + 1), b(N + 1);
 in >> span(a).subspan(1) >> span(b).subspan(1);
 const auto c= gcd_convolve(a, b);
 out.print(span(c).subspan(1));
 return 0;
}
