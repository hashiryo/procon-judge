#pragma once
// NeoLibrary の Matrix<ZMod<2>> (neo/base/core/linalg/BitMatrix.hpp の bit の実装を、neo/base/core/linalg/gf2_matrix.hpp が受ける) と自由関数 inverse。中は BitMatrix の inverse。
#include "../common.hpp"
#include "neo/base/core/linalg/gf2_matrix.hpp"
inline vector<string> run(int, const vector<string>& a) {
 const auto r= inverse(Matrix<ZMod<2>>(a));
 return r ? r->to_strings() : vector<string>{};
}
