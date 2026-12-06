#pragma once
// 参照実装 (ライブラリを読まない、intrinsics を使わない)。Reeds–Sloane の算法をそのまま書く。
// m を試し割りで素因数分解し、素数べき p^e ごとに解いて、係数ごとに中国剰余定理でまとめる。
#include <vector>
namespace rs_ref {
using u64 = unsigned long long;
using u128 = unsigned __int128;
inline u64 mul(u64 a, u64 b, u64 m) { return (u64)(u128(a) * b % m); }
inline u64 add(u64 a, u64 b, u64 m) { return a + b >= m ? a + b - m : a + b; }
inline u64 sub(u64 a, u64 b, u64 m) { return a >= b ? a - b : a + m - b; }
inline u64 inv(u64 a, u64 m) {  // 拡張 Euclid。gcd(a, m) = 1 のとき
  long long r0 = (long long)m, r1 = (long long)a, t0 = 0, t1 = 1;
  while (r1) {
    const long long q = r0 / r1, r2 = r0 - q * r1, t2 = t0 - q * t1;
    r0 = r1, r1 = r2, t0 = t1, t1 = t2;
  }
  return (u64)((t0 % (long long)m + (long long)m) % (long long)m);
}
// 素数べき p^e を法とする復元。Q (長さ L+1、定数項 1) を返し、L を l に書く。
inline std::vector<u64> pp(const std::vector<u64>& a, u64 p, int e, u64 pe, int& l) {
  const int n = (int)a.size();
  std::vector<std::vector<u64>> Q(e), B(e);
  std::vector<int> L(e, 0), Lb(e, 0), nb(e, -1);
  std::vector<u64> tb(e, 1), t(e);
  std::vector<int> u(e), ln(e);
  for (int j = 0; j < e; ++j) Q[j] = {1};
  for (int j = 1; j < e; ++j) Q[j][0] = Q[j - 1][0] * p;
  for (int i = 0; i < n; ++i) {
    for (int j = 0; j < e; ++j) {
      const auto& q = Q[j];
      const int len = (int)q.size() < i + 1 ? (int)q.size() : i + 1;
      u64 s = 0;
      for (int k = 0; k < len; ++k) s = add(s, mul(q[k], a[i - k], pe), pe);
      if (s == 0) u[j] = e, t[j] = 1;
      else {
        int v = 0;
        u64 x = s;
        while (x % p == 0) x /= p, ++v;
        u[j] = v, t[j] = x;
      }
    }
    for (int j = 0; j < e; ++j) {
      if (u[j] == e) ln[j] = L[j];
      else {
        const int k = e - 1 - u[j];
        ln[j] = nb[k] < 0 ? i + 1 : (L[j] > Lb[k] + i - nb[k] ? L[j] : Lb[k] + i - nb[k]);
      }
    }
    std::vector<std::vector<u64>> old(e);
    std::vector<char> hold(e, 0);
    for (int j = 0; j < e; ++j) {
      if (L[j] >= ln[j]) continue;
      const int k = e - 1 - u[j];
      if (!hold[k]) old[k] = Q[k], hold[k] = 1;
    }
    for (int j = 0; j < e; ++j) {
      if (u[j] == e) continue;
      const int k = e - 1 - u[j];
      if (nb[k] < 0) continue;
      const u64 c = mul(t[j], inv(tb[k], pe), pe);
      const int sh = i - nb[k];
      auto& q = Q[j];
      if ((int)q.size() < sh + (int)B[k].size()) q.resize(sh + B[k].size(), 0);
      for (int x = 0; x < (int)B[k].size(); ++x) q[sh + x] = sub(q[sh + x], mul(c, B[k][x], pe), pe);
    }
    for (int j = 0; j < e; ++j) {
      if (L[j] >= ln[j]) continue;
      const int k = e - 1 - u[j];
      B[j] = old[k], Lb[j] = L[k], nb[j] = i, tb[j] = t[k];
    }
    for (int j = 0; j < e; ++j) {
      if (L[j] < ln[j]) Q[j].resize(ln[j] + 1, 0);
      L[j] = ln[j];
    }
  }
  l = L[0];
  return Q[0];
}
}  // namespace rs_ref
inline vector<u64> run(const vector<u64>& a, u64 m) {
  using namespace rs_ref;
  if (m <= 1 || a.empty()) return {};
  std::vector<std::pair<u64, int>> f;
  u64 t = m;
  for (u64 p = 2; p * p <= t; ++p)
    if (t % p == 0) {
      int e = 0;
      while (t % p == 0) t /= p, ++e;
      f.push_back({p, e});
    }
  if (t > 1) f.push_back({t, 1});
  const int E = (int)f.size();
  std::vector<std::vector<u64>> qs(E);
  std::vector<u64> pes(E);
  int L = 0;
  for (int j = 0; j < E; ++j) {
    const auto [p, e] = f[j];
    u64 pe = 1;
    for (int k = 0; k < e; ++k) pe *= p;
    pes[j] = pe;
    int lj;
    qs[j] = pp(a, p, e, pe, lj);
    if (lj > L) L = lj;
  }
  vector<u64> res(L);
  if (E == 1) {
    for (int i = 1; i <= L; ++i) res[i - 1] = qs[0][i] ? pes[0] - qs[0][i] : 0;
    return res;
  }
  std::vector<u64> cj(E);
  for (int j = 0; j < E; ++j) cj[j] = inv(m / pes[j] % pes[j], pes[j]);
  for (int i = 1; i <= L; ++i) {
    u64 x = 0;
    for (int j = 0; j < E; ++j)
      if (i < (int)qs[j].size()) x = add(x, mul(mul(qs[j][i], m / pes[j], m), cj[j], m), m);
    res[i - 1] = x ? m - x : 0;
  }
  return res;
}
