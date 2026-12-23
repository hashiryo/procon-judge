#include <vector>
#include "neo/algo/compute/nt/mul_mod2n_convolution.hpp"
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/ntt.hpp"
#include "neo/base/core/io/PrinterSimd.hpp"
#include "neo/base/core/io/ScannerSimd.hpp"
using namespace std;
// c_k = Σ_{i j ≡ k (mod 2^n)} a_i b_j。添字を 2^s u の段に分け、奇数の側を ±5^k の巡回群の DFT (NTT の核) で回す。
// 入出力は ScannerSimd と PrinterSimd。
signed main() {
 ScannerSimd in;
 PrinterSimd out;
 int n;
 in >> n;
 const size_t sz= size_t(1) << n;
 using K= ZMod<998244353>;
 vector<K> a(sz), b(sz);
 in >> a >> b;
 const auto c= mul_mod2n_convolution(n, a, b);
 out.print(c);
 out.flush();
 return 0;
}
