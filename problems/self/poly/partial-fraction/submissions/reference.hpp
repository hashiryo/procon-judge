#pragma once
// 参照実装 (ライブラリを読まない、intrinsics を使わない)。部分分数分解を素朴な O(n^2) で書く。
// c_i = fr(a_i) / Π_{j≠i} (a_i - a_j)。fr は f を反転した多項式で、Horner 法で値を出す。
// 割り算は、Π_{j≠i} の値をまとめて作ってから、1 回の逆元と前後の積で全部の逆元を作る (batch inversion)。
#include <vector>
namespace pf_ref {
using u64 = unsigned long long;
constexpr u64 M = 998244353;
inline u64 pw(u64 x, u64 e) {
  u64 r = 1;
  for (x %= M; e; e >>= 1, x = x * x % M)
    if (e & 1) r = r * x % M;
  return r;
}
}  // namespace pf_ref
inline vector<u32> run(const vector<u32>& f, const vector<u32>& a) {
  using namespace pf_ref;
  const int n = (int)a.size();
  vector<u32> c(n);
  if (n == 0) return c;
  // dg_i = Π_{j≠i} (a_i - a_j)
  vector<u64> dg(n, 1);
  for (int i = 0; i < n; ++i)
    for (int j = 0; j < n; ++j)
      if (i != j) dg[i] = dg[i] * ((a[i] + M - a[j]) % M) % M;
  // 前からの積と、1 回の逆元で、全部の逆元を作る
  vector<u64> pre(n + 1, 1), iv(n);
  for (int i = 0; i < n; ++i) pre[i + 1] = pre[i] * dg[i] % M;
  u64 cur = pw(pre[n], M - 2);
  for (int i = n - 1; i >= 0; --i) iv[i] = cur * pre[i] % M, cur = cur * dg[i] % M;
  for (int i = 0; i < n; ++i) {
    u64 fr = 0;
    for (int k = 0; k < n; ++k) {
      fr = fr * a[i] % M;
      if (k < (int)f.size()) fr += f[k];
      if (fr >= M) fr -= M;
    }
    c[i] = u32(fr * iv[i] % M);
  }
  return c;
}
