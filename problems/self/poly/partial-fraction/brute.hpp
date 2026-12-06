#pragma once
// 愚直解。参照実装とは別の書き方で書く。分母の多項式 g = Π(x - a_j) の係数を先に作り、
// g' と f の反転を Horner 法で各点に評価して、c_i = fr(a_i) / g'(a_i) を出す (割り算は 1 つずつ逆元)。
#include <vector>
namespace pf_brute {
using u64 = unsigned long long;
constexpr u64 M = 998244353;
inline u64 pw(u64 x, u64 e) {
  u64 r = 1;
  for (x %= M; e; e >>= 1, x = x * x % M)
    if (e & 1) r = r * x % M;
  return r;
}
}  // namespace pf_brute
inline vector<u32> run(const vector<u32>& f, const vector<u32>& a) {
  using namespace pf_brute;
  const int n = (int)a.size();
  vector<u32> c(n);
  if (n == 0) return c;
  // g = Π (x - a_j), 係数は g[i] が x^i
  vector<u64> g{1};
  for (int j = 0; j < n; ++j) {
    vector<u64> ng(g.size() + 1, 0);
    for (int i = 0; i < (int)g.size(); ++i) {
      ng[i + 1] = (ng[i + 1] + g[i]) % M;
      ng[i] = (ng[i] + (M - a[j]) * g[i] % M) % M;
    }
    g = ng;
  }
  // fr は f の反転 (長さ n に 0 詰め)、g' は g の微分
  for (int i = 0; i < n; ++i) {
    u64 frv = 0;
    for (int k = 0; k < n; ++k) {
      frv = frv * a[i] % M;
      if (k < (int)f.size()) frv += f[k];
      if (frv >= M) frv -= M;
    }
    u64 dgv = 0;
    for (int k = n; k >= 1; --k) dgv = (dgv * a[i] + g[k] * k) % M;
    c[i] = u32(frv * pw(dgv, M - 2) % M);
  }
  return c;
}
