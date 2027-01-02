#pragma once
// poly_factorize の試作。余りの Barrett と Frobenius の行列の AVX2 に加え、1 次の因子を tangent Graeffe の根の列挙で求める。
// p = 998244353 のときだけ、法をコンパイル時の定数にしてその道を通す。
#include <vector>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/ntt.hpp"
#include "_shared/poly/poly_factorize_graeffe.hpp"
namespace factorization_graeffe_submission {
template <class Z> vector<pair<int, vector<u32>>> run_with(const vector<u32>& a) {
 vector<Z> f(a.size());
 for(size_t i= 0; i < a.size(); ++i) f[i]= Z(a[i]);
 vector<pair<int, vector<u32>>> res;
 for(auto& [g, e]: poly_factorize_fast(f)) {
  vector<u32> b(g.size());
  for(size_t i= 0; i < g.size(); ++i) b[i]= g[i].val();
  res.push_back({e, b});
 }
 return res;
}
}  // namespace factorization_graeffe_submission
inline vector<pair<int, vector<u32>>> run(u32 p, const vector<u32>& a) {
 if(p == 998244353) return factorization_graeffe_submission::run_with<ZMod<998244353>>(a);
 ZMod<0>::set_mod(p);
 return factorization_graeffe_submission::run_with<ZMod<0>>(a);
}
