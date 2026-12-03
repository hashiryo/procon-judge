#include "pj.hpp"
// Prefix Sum of Polynomial (1 <= N <= 524288、g(n) = sum_(i < n) f(i)) を、
// NeoLibrary の polynomial_prefix_sum で解く。
// g の係数を、f_j j! と Bernoulli 数 B_j / j! の畳み込みで直接作る O(N log N)。
// 写し (yosupo_409571.cpp) と同じ方式で、ベルヌーイ数は 1/(j+1)! の逆元から作る。
#include "neo/algo/compute/poly/polynomial_prefix_sum.hpp"
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/ntt.hpp"

using Mint= ZMod<998244353>;

signed main() {
 int n;
 must_scan(scanf("%d", &n), 1);
 const vector<i64> a= read_ints(n);
 vector<Mint> f(n);
 for (int i= 0; i < n; ++i) f[i]= a[i];
 const vector<Mint> g= polynomial_prefix_sum(f);
 vector<u32> ans(g.size());
 for (int i= 0; i < int(g.size()); ++i) ans[i]= g[i].val();
 print_all(ans, ' ');
}
