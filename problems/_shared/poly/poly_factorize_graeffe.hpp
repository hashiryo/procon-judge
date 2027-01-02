#pragma once
// poly_factorize_fast に、1 次の因子を tangent Graeffe の根の列挙で求める道を足したもの。
// Z がコンパイル時の法で NTT の核 (ntt.hpp など) が読まれているときだけ使う (poly_roots の切り替えと同じ)。
#include <vector>
#include "neo/base/core/convolve/ntt_common.hpp"
#include "_shared/poly/poly_factorize_fast.hpp"
#include "neo/algo/compute/poly/poly_roots.hpp"
namespace pfb_internal {
template <class Z> constexpr bool can_roots() {
 if constexpr(ntt_internal::static_ntt_mod<Z>::value) return requires { typename ntt_internal::default_ntt<Z>::type; };
 else return false;
}
template <class Z> struct LinearRoots<Z, std::enable_if_t<can_roots<Z>()>> {
 static constexpr bool enabled= true;
 static poly<Z> get(const poly<Z>& g) { return poly_roots<Z>(g); }
};
}  // namespace pfb_internal
