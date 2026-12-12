#pragma once
#include <vector>
// NeoLibrary の factorize を呼ぶ。n <= 10^9 の素因数を重複込みで昇順に返す。
#include "neo/algo/compute/nt/factorize.hpp"

inline std::vector<unsigned long long> run(unsigned long long n) {
  return factorize(n);
}
