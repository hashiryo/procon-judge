#pragma once
// 段の木で 16 個ずつまとめ、端の組は決まった回数で回す版。
#include "_seg2d.hpp"
using Solver = TriangleSolver<Seg2dEngine<4, true>>;
