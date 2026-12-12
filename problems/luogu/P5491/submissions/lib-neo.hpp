#pragma once
#include <algorithm>
#include <array>
#include <vector>
// NeoLibrary の sqrt_mod を呼ぶ。p の剰余で道を分け (Atkin、Tonelli-Shanks、Lucas 列)、
// 10^4 問の平方根をまとめて測る。返すのは小さい方の解。
#include "neo/base/core/nt/sqrt_mod.hpp"

inline std::vector<long long> run(const std::vector<std::array<unsigned long long, 2>>& qs) {
  std::vector<long long> r;
  r.reserve(qs.size());
  for (const auto& e : qs) {
    const long long x = sqrt_mod(e[0], e[1]);
    if (x < 0) {
      r.push_back(-1);
      continue;
    }
    const unsigned long long p = e[1], u = (unsigned long long)x;
    r.push_back((long long)(u < p - u ? u : p - u));
  }
  return r;
}
