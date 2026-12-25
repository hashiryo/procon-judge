#pragma once
// 実験: 翻訳単位全体を gcc の -O3 にする (元の提出と同じ)。結果を見たら消す。
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC optimize("O3")
#endif
// NeoLibrary の MultiplicativePrefixSums (reinsirk の sirkit-cpp-library の写し、CC0)。素数の個数と和を組の型で
// 1 回の篩にまとめ、f(p^e) = a e + b p の n までの和を prefix_sum で求める。値の型は NeoLibrary の ZMod。
#include "common.hpp"
#include "neo/algo/count/nt/MultiplicativePrefixSums.hpp"
#include "neo/base/core/algebra/ZMod.hpp"

struct Solver {
  using Z = ZMod<MF_MOD>;
  struct Pair {  // (素数の個数, 素数の和)
    Z c, s;
    Pair() = default;
    Pair(Z x, Z y) : c(x), s(y) {}
    explicit Pair(std::uint64_t v) : c(v), s(v) {}
    Pair &operator+=(const Pair &o) { return c += o.c, s += o.s, *this; }
    Pair &operator-=(const Pair &o) { return c -= o.c, s -= o.s, *this; }
    friend Pair operator+(Pair x, const Pair &y) { return x += y; }
    friend Pair operator-(Pair x, const Pair &y) { return x -= y; }
    friend Pair operator*(const Pair &x, const Pair &y) { return {x.c * y.c, x.s * y.s}; }
  };
  u64 n, a, b;
  u32 ans = 0;
  Solver(u64 n_, u64 a_, u64 b_) : n(n_), a(a_), b(b_) {}
  void run() {
    const Z za = Z(a), zb = Z(b), half = Z(2).inv();
    const MultiplicativePrefixSums s(n);
    const auto ps = s.prime_prefix_sums([](std::uint64_t p) { return Pair{Z(1), Z(p)}; },
                                        [&](std::uint64_t x) { const Z v(x); return Pair{v, v * (v + Z(1)) * half}; });
    std::vector<Z> g;
    g.reserve(ps.size());
    for (const auto &e : ps) g.push_back(za * e.c + zb * e.s);
    ans = s.prefix_sum(g, [&](std::uint64_t p, unsigned e) { return za * Z(e) + zb * Z(p); }).val();
  }
  u64 answer() const { return ans; }
};
