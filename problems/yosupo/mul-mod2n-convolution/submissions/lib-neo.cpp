#include <vector>
#include "neo/algo/compute/nt/mul_mod2n_convolution.hpp"
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/ntt.hpp"
#include "neo/base/core/io/Printer.hpp"
#include "neo/base/core/io/Scanner.hpp"
using namespace std;
// c_k = Σ_{i j ≡ k (mod 2^n)} a_i b_j。添字を 2^s u の段に分け、奇数の側を ±5^k の巡回群の DFT (NTT の核) で回す。
// 入出力は Scanner と Printer。
signed main() {
 Scanner in;
 Printer out;
 int n;
 in >> n;
 const size_t sz= size_t(1) << n;
 using K= ZMod<998244353>;
 vector<K> a(sz), b(sz);
 for (auto* v: {&a, &b})
  for (auto& x: *v) {
   unsigned u;
   in >> u;
   x= K::raw(u);
  }
 const auto c= mul_mod2n_convolution(n, a, b);
 for (size_t i= 0; i < sz; ++i) out << c[i].val() << (i + 1 == sz ? '\n' : ' ');
 out.flush();
 return 0;
}
