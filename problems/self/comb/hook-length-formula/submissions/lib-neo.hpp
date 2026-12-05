#pragma once
// NeoLibrary の hook_length_formula (neo/algo/count/comb/hook_length_formula.hpp) を呼ぶ提出。
// フック長を全部掛けて 1 回の inv で割り、n! は Factorial で取る。
#include "neo/algo/count/comb/hook_length_formula.hpp"

unsigned run(const vector<int> &rows) { return hook_length_formula<ZMod<998244353>>(rows).val(); }
