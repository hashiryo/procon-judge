#pragma once
// 参照実装 (ライブラリを読まない)。素数 mod 999983 の階乗と逆階乗の表を作って答える。
#include <vector>
inline std::vector<unsigned> run(const std::vector<unsigned> &ns, const std::vector<unsigned> &rs) {
  constexpr unsigned P = 999983;
  auto pw = [](unsigned long long a, unsigned long long e) {
    unsigned long long r = 1;
    for (; e; e >>= 1, a = a * a % P)
      if (e & 1) r = r * a % P;
    return (unsigned)r;
  };
  std::vector<unsigned> fac(P), ifac(P);
  fac[0] = 1;
  for (unsigned i = 1; i < P; ++i) fac[i] = (unsigned)((unsigned long long)fac[i - 1] * i % P);
  ifac[P - 1] = pw(fac[P - 1], P - 2);
  for (unsigned i = P - 1; i > 0; --i) ifac[i - 1] = (unsigned)((unsigned long long)ifac[i] * i % P);
  std::vector<unsigned> ans;
  ans.reserve(ns.size());
  for (size_t i = 0; i < ns.size(); ++i) {
    const unsigned n = ns[i], r = rs[i];
    ans.push_back((unsigned)((unsigned long long)fac[n] * ifac[r] % P * ifac[n - r] % P));
  }
  return ans;
}
