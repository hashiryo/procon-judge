#pragma once
#include <string>
#include <utility>

#include "neo/base/core/nt/BigInt.hpp"

// NeoLibrary の BigInt (10^9 進、積は 3 素数の NTT、割り算は Knuth の D と Newton 法) で
// Euclid の gcd を取る。余りは BigInt の divmod で出す。
struct Solver {
  BigInt a, b;
  Solver(const std::string &sa, const std::string &sb) : a(BigInt::read(sa)), b(BigInt::read(sb)) {}
  void run() {
    while (!b.is_zero()) {
      BigInt r = a % b;
      a = std::move(b);
      b = std::move(r);
    }
  }
  std::string answer() const { return a.to_string(); }
};
