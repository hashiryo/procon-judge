#pragma once
// NeoLibrary の inv_gcd (neo/base/core/nt/inv_gcd.hpp) の第 1 成分 (gcd) だけを返す。
// inv_gcd は b >= 1 を前提にするので、b == 0 の組は gcd(a, 0) = a をそのまま返す。
#include "_shared/modulo-test/_common.hpp"
#include "neo/base/core/nt/inv_gcd.hpp"
inline u64 run(u64 a, u64 b) { return b ? (u64)inv_gcd(a, b).first : a; }
