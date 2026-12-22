#pragma once
// 時間の内訳を見る実験。409561 の写しを、測る前に 1 度済ませてから測る。
#define Solver PortSolver
#include "yosupo_409561.hpp"
#undef Solver
struct Solver: PortSolver {
 Solver(const std::vector<i64>& a, const std::vector<i64>& b): PortSolver(a, b) { PortSolver::run(); }
};
