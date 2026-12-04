#pragma once
#include "../common.hpp"
#include "neo/base/core/convolve/mod2n.hpp"

// 5 本の NTT 素数 (積は 2^149 ほど) で回し、Garner で mod 2^64 に戻す核。min(n, m) <= 2^19 で
// 真の整数の和が素数の積に収まるので、2^64 のラップアラウンドが一意に戻る。
inline vector<u64> run(const vector<u64>& a, const vector<u64>& b) {
 if (a.empty() || b.empty()) return {};
 return convolve<Mod2N>(a, b);
}
