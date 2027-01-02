#pragma once
// NeoLibrary の reeds_sloane (neo/algo/compute/poly/reeds_sloane.hpp) を素数 mod 998244353 で呼ぶ。
// 法が素数のときは berlekamp_massey と同じ答えになる (md)。
#include <vector>
#include "neo/algo/compute/poly/reeds_sloane.hpp"

inline vector<u32> run(const vector<u32>& a) {
 return reeds_sloane(a, (u32)998244353);
}
