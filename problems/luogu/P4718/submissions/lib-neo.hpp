#pragma once
#include <vector>
// NeoLibrary の is_prime と factorize を呼ぶ。is_prime は Baillie-PSW、factorize は試し割りと
// Pollard rho と ECM で、重い入力をまとめて測る。素数のときは 0 を返す。
#include "neo/algo/compute/nt/factorize.hpp"
#include "neo/base/core/nt/is_prime.hpp"

inline std::vector<unsigned long long> run(const std::vector<unsigned long long>& ns) {
  std::vector<unsigned long long> r;
  r.reserve(ns.size());
  for (auto n : ns) {
    if (is_prime(n)) {
      r.push_back(0);
      continue;
    }
    const auto f = factorize(n);
    r.push_back(f.back());
  }
  return r;
}
