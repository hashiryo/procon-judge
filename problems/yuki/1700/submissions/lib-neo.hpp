#pragma once
// NeoLibrary の kth_root を呼ぶ。yosupo-kth-root-integer の lib-neo.hpp と同じ部品を、
// floor(sqrt(N)) だけの複数ケースの問題で測る。
#include <vector>

#include "neo/algo/compute/nt/kth_root.hpp"

inline std::vector<unsigned long long> run(const std::vector<unsigned long long>& ns) {
  std::vector<unsigned long long> r;
  r.reserve(ns.size());
  for (auto n : ns) r.push_back(kth_root(n, 2));
  return r;
}
