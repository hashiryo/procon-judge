#include <cstdio>
#include <vector>
#include "neo/algo/compute/nt/mul_mod2n_convolution.hpp"
#include "neo/base/core/algebra/ZMod.hpp"
using namespace std;
// c_k = Σ_{i j ≡ k (mod 2^n)} a_i b_j。添字を 2^s u の段に分け、奇数の側を ±5^k の巡回群の DFT で回す。
signed main() {
 int n;
 if (scanf("%d", &n) != 1) return 1;
 const size_t sz= size_t(1) << n;
 using K= ZMod<998244353>;
 vector<K> a(sz), b(sz);
 for (auto& x: a) {
  unsigned v;
  scanf("%u", &v);
  x= K::raw(v);
 }
 for (auto& x: b) {
  unsigned v;
  scanf("%u", &v);
  x= K::raw(v);
 }
 const auto c= mul_mod2n_convolution(n, a, b);
 for (size_t i= 0; i < sz; ++i) printf("%u%c", c[i].val(), i + 1 == sz ? '\n' : ' ');
 return 0;
}
