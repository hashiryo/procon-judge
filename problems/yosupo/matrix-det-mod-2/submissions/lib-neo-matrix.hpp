#pragma once
// NeoLibrary の Matrix<ZMod<2>> (neo/base/core/linalg/BitMatrix.hpp の bit の実装) と自由関数 det。中は BitMatrix の det。
#include "../common.hpp"
#include "neo/base/core/linalg/BitMatrix.hpp"
inline int run(int, const vector<string>& a) { return det(Matrix<ZMod<2>>(a)).val(); }
