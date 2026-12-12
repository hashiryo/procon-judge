#pragma once
#include <vector>

#include "neo/algo/count/nt/squarefree.hpp"

// NeoLibrary の squarefree_count (n 以下の無平方数の個数) を 1 問ずつ呼ぶ。
// この関数は呼ぶたびに μ を D = min(√n, 2×10^7) まで篩い直すので、T = 100、
// n = 10^14 の最重ケースは手元の M2 で 4 秒ほどかかる。問いの列をまとめて受けて
// 篩を共有する口は、今のヘッダには無い。
inline std::vector<unsigned long long> run(const std::vector<unsigned long long> &ns) {
  std::vector<unsigned long long> res;
  res.reserve(ns.size());
  for (auto n : ns) res.push_back(squarefree_count(n));
  return res;
}
