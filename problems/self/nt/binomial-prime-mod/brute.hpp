#pragma once
// 愚直解 (突き合わせ用)。n C r = n(n-1)...(n-r+1) / r! を mod 999983 で計算する。n <= 60 ほど。
#include <vector>
inline std::vector<unsigned> run(const std::vector<unsigned> &ns, const std::vector<unsigned> &rs) {
  constexpr unsigned long long P = 999983;
  auto pw = [](unsigned long long a, unsigned long long e) {
    unsigned long long r = 1;
    for (; e; e >>= 1, a = a * a % P)
      if (e & 1) r = r * a % P;
    return r;
  };
  std::vector<unsigned> ans;
  ans.reserve(ns.size());
  for (size_t i = 0; i < ns.size(); ++i) {
    const unsigned n = ns[i], r = rs[i];
    unsigned long long num = 1, den = 1;
    for (unsigned j = 1; j <= r; ++j) {
      num = num * (n - r + j) % P;
      den = den * j % P;
    }
    ans.push_back((unsigned)(num * pw(den, P - 2) % P));
  }
  return ans;
}
