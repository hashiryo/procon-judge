#pragma once
// NeoLibrary の Reeds–Sloane (neo/algo/compute/poly/reeds_sloane.hpp)。
#include "neo/algo/compute/poly/reeds_sloane.hpp"
inline vector<u64> run(const vector<u64>& a, u64 m) { return reeds_sloane(a, m); }
