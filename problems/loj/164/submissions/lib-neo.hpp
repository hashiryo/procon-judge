#pragma once
#include <string>

#include "neo/base/core/nt/BigInt.hpp"

// NeoLibrary の BigInt (10^9 進、除算は除数か商が短いとき Knuth の D、長いとき Newton 法) で
// floor(a / b) を出す。
struct Solver {
  BigInt a, b, q;
  Solver(const std::string &sa, const std::string &sb) : a(BigInt::read(sa)), b(BigInt::read(sb)) {}
  void run() { q = a / b; }
  std::string answer() const { return q.to_string(); }
};
