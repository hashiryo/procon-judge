#pragma once
#include <vector>

#include "neo/algo/count/nt/totient_sum.hpp"

// NeoLibrary の totient_sum (Φ の単点) を使う。H = Φ(N)^2 を返す。
// totient_sum は Θ(N^{2/3}) で、N <= 10^4、T <= 50 なら十分に軽い。
inline std::vector<unsigned long long> run(const std::vector<unsigned long long> &ns) {
  std::vector<unsigned long long> res;
  res.reserve(ns.size());
  for (auto n : ns) {
    const unsigned __int128 s = totient_sum(n);
    res.push_back((unsigned long long)(s * s));
  }
  return res;
}
