#pragma once
// 参照実装 (ライブラリを読まない)。各 n について 1 から n まで順に掛ける。
#include <vector>
inline std::vector<unsigned> run(const std::vector<unsigned> &ns) {
  constexpr unsigned long long P = 998244353;
  std::vector<unsigned> ans;
  ans.reserve(ns.size());
  for (unsigned n : ns) {
    unsigned long long r = 1;
    for (unsigned i = 2; i <= n; ++i) r = r * i % P;
    ans.push_back((unsigned)r);
  }
  return ans;
}
