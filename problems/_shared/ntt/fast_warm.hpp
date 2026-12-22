#pragma once
// 305538 (yosupo_fastest.hpp) の畳み込みを、先に触っておいた作業の配列で呼ぶ実験の道具 (2026-12-22)。
// yosupo_fastest.hpp を include したあとに読む。値を取ったら、使う提出と一緒に消す。
#include <algorithm>
namespace fast_warm {
alignas(64) inline u32 fa[1 << 21], fb[1 << 21];
[[maybe_unused]] static const bool ready= (std::fill(fa, fa + (1 << 21), 1u), std::fill(fb, fb + (1 << 21), 1u), true);
// a と b の積を fa に作って返す。
inline u32* conv(const u32* a, int n, const u32* b, int m) {
 using namespace yosupo_fastest_ntt;
 using namespace yosupo_fastest_ntt::NTT_interal;
 static constexpr NTT32_info fntt(998244353);
 int l= 64;
 while (l < n + m - 1) l<<= 1;
 std::copy(a, a + n, fa), std::fill(fa + n, fa + l, 0u);
 std::copy(b, b + m, fb), std::fill(fb + m, fb + l, 0u);
 fntt._vec_dif((I256*)fa, l >> 3), fntt._vec_dif((I256*)fb, l >> 3);
 fntt._vec_cvdt8((I256*)fa, (I256*)fb, l >> 3), fntt._vec_dit((I256*)fa, l >> 3);
 return fa;
}
}  // namespace fast_warm
