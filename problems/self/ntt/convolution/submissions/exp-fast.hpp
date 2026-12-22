#pragma once
// 初回の費用の切り分け: yosupo-convolution-mod の 305538 (intrinsics だけの速い提出) を、この問題の口で呼ぶ。
#include <algorithm>
#include "yosupo/convolution-mod/submissions/yosupo_fastest.hpp"
struct Kernel {
 static void convolve_range(const u32* a, int n, const u32* b, int m, int, int, u32* c) {
  using namespace yosupo_fastest_ntt;
  using namespace yosupo_fastest_ntt::NTT_interal;
  static constexpr NTT32_info fntt(998244353);
  idt l= bcl(std::max<idt>(64, n + m - 1));
  auto f= lalloc<nu32>(l), g= lalloc<nu32>(l);
  ntt_copy(f, a, n), ntt_clear(f + n, l - n), ntt_copy(g, b, m), ntt_clear(g + m, l - m);
  fntt._vec_dif((I256*)f, l >> 3), fntt._vec_dif((I256*)g, l >> 3);
  fntt._vec_cvdt8((I256*)f, (I256*)g, l >> 3), fntt._vec_dit((I256*)f, l >> 3);
  std::copy(f, f + n + m - 1, c);
  lfree(f, l), lfree(g, l);
 }
};
