#include "pj.hpp"
// NeoLibrary の poly_product で多項式の列の積を出す。次数の小さい 2 本を組にして掛ける (Huffman)。
// 入力の N 本をそのまま渡し、積の係数を並べる。a_{i,d_i} は 0 でないので、積の次数は Σ d_i になり、
// 戻り値の長さは Σ d_i + 1 (N = 0 のときは 1 項で 1)。
// 写し (yosupo_409448.cpp) は 8 レーンの AVX2 と変換の使い回しで、掛ける順も次数で並べた木を割る形。
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/ntt.hpp"
#include "neo/base/core/poly/poly_product.hpp"

using Mint = ZMod<998244353>;

signed main() {
  int n;
  must_scan(scanf("%d", &n), 1);
  vector<vector<Mint>> fs(n);
  for (auto& f : fs) {
    int d;
    must_scan(scanf("%d", &d), 1);
    f.resize(d + 1);
    for (auto& x : f) {
      u32 v;
      must_scan(scanf("%u", &v), 1);
      x = Mint(v);
    }
  }
  const vector<Mint> f = poly_product(std::move(fs));
  vector<u32> ans(f.size());
  for (size_t i = 0; i < f.size(); ++i) ans[i] = f[i].val();
  print_all(ans, ' ');
}
