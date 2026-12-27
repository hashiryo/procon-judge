#pragma once
// 段の木で 16 個ずつまとめる版。
#include "_seg2d.hpp"
using Solver = TriangleSolver<Seg2dEngine<4, false>>;
