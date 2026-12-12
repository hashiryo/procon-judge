#pragma once
#include <string>

#include "neo/base/core/nt/BigInt.hpp"

// NeoLibrary の BigInt の gcd (Lehmer の gcd) をそのまま呼ぶ。
struct Solver {
  BigInt a, b;
  Solver(const std::string &sa, const std::string &sb) : a(BigInt::read(sa)), b(BigInt::read(sb)) {}
  void run() { a = gcd(a, b); }
  std::string answer() const { return a.to_string(); }
};
