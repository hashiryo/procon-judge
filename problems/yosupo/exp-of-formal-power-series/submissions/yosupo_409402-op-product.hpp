#pragma once
// 実験: 写し yosupo_409402 に、同じ同梱ライブラリの長さ 2^18 の積と逆変換を 64 回足したもの。写しとの差を 64 で割ると、核の 1 回あたりの値になる。
// x86 以外では写しと同じ。
#define Solver PortSolver
#include "yosupo_409402.hpp"
#undef Solver
struct Solver: PortSolver {
#if defined(__x86_64__)
 static constexpr int LG= 18;
 poly::Arena arena2{poly::Transform::words(LG) + 2 * poly::Arena::footprint(std::size_t(1) << LG)};
 poly::Transform t{arena2, LG};
 std::span<std::uint32_t> x= arena2.take(std::size_t(1) << LG), y= arena2.take(std::size_t(1) << LG);
 explicit Solver(const std::vector<i64>& a): PortSolver(a) {
  for (std::size_t i= 0; i < x.size(); ++i) x[i]= y[i]= std::uint32_t(i + 1);
  op();
 }
 void op() { t.inverse_product(x, y, x, poly::Half::kBoth); }
 void run() {
  PortSolver::run();
  for (int i= 0; i < 64; ++i) op();
 }
#else
 using PortSolver::PortSolver;
#endif
};
