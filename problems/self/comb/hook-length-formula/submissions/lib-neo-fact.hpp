#pragma once
// NeoLibrary の hook_length_formula の、Factorial を渡す口を使う提出。
// 階乗の表を run の呼び出しをまたいで持ち回すので、呼び出しごとに表を組み直さない。
// 手書きで表を持ち回す direct.hpp と比べるためのもの。
#include "neo/algo/count/comb/hook_length_formula.hpp"

unsigned run(const vector<int> &rows) {
  static Factorial<ZMod<998244353>> f;
  return hook_length_formula<ZMod<998244353>>(rows, f).val();
}
