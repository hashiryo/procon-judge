#pragma once
#include "../common.hpp"
#include "neo/base/core/convolve/mod2n_scalar.hpp"

// Codeforces の 64 KiB に収めるためのスカラーの核の版 (neo/base/core/convolve/mod2n_scalar.hpp) の確かめ。
// 核のほかは lib-neo.hpp と同じ。
inline vector<u64> run(const vector<u64>& a, const vector<u64>& b) {
 if (a.empty() || b.empty()) return {};
 return convolve<Mod2N>(a, b);
}
