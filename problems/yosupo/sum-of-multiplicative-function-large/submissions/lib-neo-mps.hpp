#pragma once
// NeoLibrary の MultiplicativePrefixSums (reinsirk の sirkit-cpp-library の写し、CC0)。素数の個数と和を
// PrimePowerSums<Z, 2> で 1 回の篩にまとめ、f(p^e) = a e + b p の n までの和を prefix_sum で求める。値の型は NeoLibrary の ZMod。
#include "common.hpp"
#include "neo/algo/count/nt/MultiplicativePrefixSums.hpp"
#include "neo/base/core/algebra/ZMod.hpp"

struct Solver {
  using Z = ZMod<MF_MOD>;
  using P = PrimePowerSums<Z, 2>;
  u64 n, a, b;
  u32 ans = 0;
  Solver(u64 n_, u64 a_, u64 b_) : n(n_), a(a_), b(b_) {}
  void run() {
    const Z za = Z(a), zb = Z(b), half = Z(2).inv();
    const MultiplicativePrefixSums s(n);
    const auto ps = s.prime_prefix_sums([](std::uint64_t p) { return P(std::array<Z, 2>{Z(1), Z(p)}); },
                                        [&](std::uint64_t x) { const Z v(x); return P(std::array<Z, 2>{v, v * (v + Z(1)) * half}); });
    std::vector<Z> g;
    g.reserve(ps.size());
    for (const auto &e : ps) g.push_back(za * e.v[0] + zb * e.v[1]);
    ans = s.prefix_sum(g, [&](std::uint64_t p, unsigned e) { return za * Z(e) + zb * Z(p); }).val();
  }
  u64 answer() const { return ans; }
};
