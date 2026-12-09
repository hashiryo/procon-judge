#pragma once
// NeoLibrary の Matrix<ZMod<2>> (neo/base/core/linalg/BitMatrix.hpp の bit の実装) の積。中は BitMatrix の積。
#include "../common.hpp"
#include "neo/base/core/linalg/BitMatrix.hpp"
inline vector<string> run(int, int, int, const vector<string>& a, const vector<string>& b) { return (Matrix<ZMod<2>>(a) * Matrix<ZMod<2>>(b)).to_strings(); }
