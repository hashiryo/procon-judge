#pragma once
// NeoLibrary の kth_root_mod (neo/algo/compute/nt/kth_root_mod.hpp) を k = 2 で呼ぶ。
// sqrt_mod と同じ問題 (X^2 ≡ Y mod P) を kth_root_mod(2, Y, P) で解いて比べる。
#include "../common.hpp"
#include "neo/algo/compute/nt/kth_root_mod.hpp"

inline vector<i64> run(const vector<array<u32, 2>>& qs) {
    vector<i64> ans;
    ans.reserve(qs.size());
    for (auto [Y, P] : qs) ans.push_back(kth_root_mod(2, Y, P));
    return ans;
}
