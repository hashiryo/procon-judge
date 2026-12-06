#pragma once
// 愚直解。参照実装とは別の書き方で、同じ算法 (素数べきごとの Reeds–Sloane) を素朴に書く。
// Q_j を変えるたびに積 P_j = Q_j S を先頭 n 項まで作り直し、Δ_j は P_j[i] を読むだけにする
// (参照実装とライブラリは Δ_j を毎回内積で作る)。中国剰余定理は 1 本ずつ併合する形。
#include <vector>
namespace rs_brute {
using u64 = unsigned long long;
using u128 = unsigned __int128;
inline u64 mul(u64 a, u64 b, u64 m) { return (u64)(u128(a) * b % m); }
inline u64 add(u64 a, u64 b, u64 m) { return a + b >= m ? a + b - m : a + b; }
inline u64 sub(u64 a, u64 b, u64 m) { return a >= b ? a - b : a + m - b; }
inline u64 inv(u64 a, u64 m) {
  long long r0 = (long long)m, r1 = (long long)a, t0 = 0, t1 = 1;
  while (r1) {
    const long long q = r0 / r1, r2 = r0 - q * r1, t2 = t0 - q * t1;
    r0 = r1, r1 = r2, t0 = t1, t1 = t2;
  }
  return (u64)((t0 % (long long)m + (long long)m) % (long long)m);
}
inline std::vector<u64> pp(const std::vector<u64>& a, u64 p, int e, u64 pe, int& l) {
  const int n = (int)a.size();
  std::vector<std::vector<u64>> Q(e), P(e), B(e);
  std::vector<int> L(e, 0), Lb(e, 0), nb(e, -1);
  std::vector<u64> tb(e, 1), t(e);
  std::vector<int> u(e), ln(e);
  for (int j = 0; j < e; ++j) Q[j] = {1};
  for (int j = 1; j < e; ++j) Q[j][0] = Q[j - 1][0] * p;
  auto rebuild = [&](int j) {  // P_j = Q_j S の先頭 n 項
    P[j].assign(n, 0);
    for (int i = 0; i < n; ++i) {
      const int len = (int)Q[j].size() < i + 1 ? (int)Q[j].size() : i + 1;
      u64 s = 0;
      for (int k = 0; k < len; ++k) s = add(s, mul(Q[j][k], a[i - k], pe), pe);
      P[j][i] = s;
    }
  };
  for (int j = 0; j < e; ++j) rebuild(j);
  for (int i = 0; i < n; ++i) {
    for (int j = 0; j < e; ++j) {
      const u64 s = P[j][i];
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
    std::vector<char> changed(e, 0);
    for (int j = 0; j < e; ++j) {
      if (u[j] == e) continue;
      const int k = e - 1 - u[j];
      if (nb[k] < 0) continue;
      const u64 c = mul(t[j], inv(tb[k], pe), pe);
      const int sh = i - nb[k];
      auto& q = Q[j];
      if ((int)q.size() < sh + (int)B[k].size()) q.resize(sh + B[k].size(), 0);
      for (int x = 0; x < (int)B[k].size(); ++x) q[sh + x] = sub(q[sh + x], mul(c, B[k][x], pe), pe);
      changed[j] = 1;
    }
    for (int j = 0; j < e; ++j) {
      if (L[j] >= ln[j]) continue;
      const int k = e - 1 - u[j];
      B[j] = old[k], Lb[j] = L[k], nb[j] = i, tb[j] = t[k];
    }
    for (int j = 0; j < e; ++j) {
      if (L[j] < ln[j]) Q[j].resize(ln[j] + 1, 0), changed[j] = 1;
      L[j] = ln[j];
    }
    for (int j = 0; j < e; ++j)
      if (changed[j]) rebuild(j);
  }
  l = L[0];
  return Q[0];
}
}  // namespace rs_brute
inline vector<u64> run(const vector<u64>& a, u64 m) {
  using namespace rs_brute;
  if (m <= 1 || a.empty()) return {};
  // 素因数分解 (小さい因数しか来ない前提の試し割り)
  std::vector<std::pair<u64, int>> f;
  u64 t = m;
  for (u64 p = 2; p * p <= t; ++p)
    if (t % p == 0) {
      int e = 0;
      while (t % p == 0) t /= p, ++e;
      f.push_back({p, e});
    }
  if (t > 1) f.push_back({t, 1});
  std::vector<std::vector<u64>> qs;
  std::vector<u64> pes;
  int L = 0;
  for (auto [p, e] : f) {
    u64 pe = 1;
    for (int k = 0; k < e; ++k) pe *= p;
    int lj;
    qs.push_back(pp(a, p, e, pe, lj));
    pes.push_back(pe);
    if (lj > L) L = lj;
  }
  // 中国剰余定理: 前から 1 本ずつ併合する (法どうしは互いに素)
  vector<u64> res(L);
  for (int i = 1; i <= L; ++i) {
    u64 x = 0, len = 1;
    for (int j = 0; j < (int)f.size(); ++j) {
      const u64 pe = pes[j], r = i < (int)qs[j].size() ? qs[j][i] : 0;
      const u64 d = sub(r, x % pe, pe), tt = mul(d, inv(len % pe, pe), pe), nl = len * pe;
      x = u64((u128(x) + mul(len, tt, nl)) % nl);
      len = nl;
    }
    res[i - 1] = x ? m - x : 0;
  }
  return res;
}
