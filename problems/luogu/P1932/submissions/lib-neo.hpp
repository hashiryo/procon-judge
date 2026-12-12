#pragma once
#include <string>
#include <vector>

#include "neo/base/core/nt/BigInt.hpp"

// NeoLibrary の BigInt (10^9 進) で和、差、積、商、余りを出す。商と余りは BigInt の divmod で、
// C++ と同じ切り捨て。
struct Solver {
  BigInt a, b, sum, diff, prod, quot, rem;
  Solver(const std::string &sa, const std::string &sb) : a(BigInt::read(sa)), b(BigInt::read(sb)) {}
  void run() {
    sum = a + b;
    diff = a - b;
    prod = a * b;
    divmod(a, b, quot, rem);
  }
  std::vector<std::string> answers() const {
    return {sum.to_string(), diff.to_string(), prod.to_string(), quot.to_string(), rem.to_string()};
  }
};
