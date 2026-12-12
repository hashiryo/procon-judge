#pragma once
#include <vector>

#include "neo/algo/count/nt/squarefree.hpp"

// NeoLibrary の squarefree_count のまとめ口 (問いの列を受ける版) を呼ぶ提出。
// μ の篩と M の表は 1 回だけ作られ、問いの列で使い回される。
inline std::vector<unsigned long long> run(const std::vector<unsigned long long> &ns) {
  return squarefree_count(ns);
}
