#pragma once
// NeoLibrary の discrete_log を呼ぶ。yosupo-discrete-logarithm-mod の lib-neo.hpp と同じ部品を、
// 合成数の法が混ざる複数ケースの問題で測る。
#include <array>
#include <vector>

#include "neo/algo/compute/nt/discrete_log.hpp"

inline std::vector<long long> run(const std::vector<std::array<unsigned long long, 3>>& qs) {
  std::vector<long long> r;
  r.reserve(qs.size());
  for (const auto& q : qs) r.push_back(discrete_log(q[0], q[2], q[1]));
  return r;
}
