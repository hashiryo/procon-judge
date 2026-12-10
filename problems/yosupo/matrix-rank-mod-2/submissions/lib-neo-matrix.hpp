#pragma once
// NeoLibrary の Matrix<ZMod<2>> (neo/base/core/linalg/BitMatrix.hpp の bit の実装を、neo/base/core/linalg/gf2_matrix.hpp が受ける) と自由関数 matrix_rank。中は BitMatrix の rank。
// 行が列より多ければ、transposed_from で文字列から転置した形で作る (lib-neo.hpp と同じ)。
#include "../common.hpp"
#include "neo/base/core/linalg/gf2_matrix.hpp"
inline int run(int n, int m, const vector<string>& a) { return n > m ? matrix_rank(Matrix<ZMod<2>>::transposed_from(a)) : matrix_rank(Matrix<ZMod<2>>(a)); }
