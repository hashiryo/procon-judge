#pragma once
// 参照実装 (提出でもある)。ライブラリを読まずに、NTT と FPS の log を手で書いたもの。
// 指数型母関数 G(x) = Σ 2^(i(i-1)/2) x^i / i! を法 998244353 で作り、log G を取って
// c_n = n! [x^n] log G を n = 1..N の順に返す。O(N log N)。
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <vector>

namespace lgc_ref_internal {
using u32 = unsigned;
using u64 = unsigned long long;
constexpr u32 MOD = 998244353;
constexpr u32 ROOT = 3;

inline u32 pow_mod(u64 a, u64 e) {
  u64 r = 1;
  for (; e; e >>= 1, a = a * a % MOD)
    if (e & 1) r = r * a % MOD;
  return (u32)r;
}

// 長さが 2 の冪のときだけ呼ぶ。inverse は逆変換 (最後に長さで割る)。
inline void ntt(std::vector<u32> &a, bool inverse) {
  const int n = (int)a.size();
  for (int i = 1, j = 0; i < n; ++i) {
    int bit = n >> 1;
    for (; j & bit; bit >>= 1) j ^= bit;
    j ^= bit;
    if (i < j) std::swap(a[i], a[j]);
  }
  for (int len = 2; len <= n; len <<= 1) {
    u32 w = pow_mod(ROOT, (MOD - 1) / len);
    if (inverse) w = pow_mod(w, MOD - 2);
    for (int i = 0; i < n; i += len) {
      u64 wn = 1;
      for (int j = 0; j < len / 2; ++j) {
        const u32 u = a[i + j];
        const u32 v = (u32)(wn * a[i + j + len / 2] % MOD);
        const u32 s = u + v;
        a[i + j] = s >= MOD ? s - MOD : s;
        a[i + j + len / 2] = u >= v ? u - v : u + MOD - v;
        wn = wn * w % MOD;
      }
    }
  }
  if (inverse) {
    const u32 inv_n = pow_mod(n, MOD - 2);
    for (u32 &x : a) x = (u32)((u64)x * inv_n % MOD);
  }
}

// a * b の先頭 need 項。小さいときは素朴に掛ける。
inline std::vector<u32> multiply(const std::vector<u32> &a, const std::vector<u32> &b, int need) {
  if (need <= 0) return {};
  if (a.empty() || b.empty()) return std::vector<u32>(need, 0);
  const int na = std::min<int>((int)a.size(), need), nb = std::min<int>((int)b.size(), need);
  if (std::min(na, nb) <= 60) {
    std::vector<u32> c(need, 0);
    for (int i = 0; i < na; ++i) {
      const u64 ai = a[i];
      for (int j = 0; j < nb && i + j < need; ++j) c[i + j] = (u32)((c[i + j] + ai * b[j]) % MOD);
    }
    return c;
  }
  int len = 1;
  while (len < na + nb - 1) len <<= 1;
  std::vector<u32> x(a.begin(), a.begin() + na), y(b.begin(), b.begin() + nb);
  x.resize(len), y.resize(len);
  ntt(x, false), ntt(y, false);
  for (int i = 0; i < len; ++i) x[i] = (u32)((u64)x[i] * y[i] % MOD);
  ntt(x, true);
  x.resize(need);
  return x;
}

// f の先頭 n 項の逆数 (f[0] != 0)。
inline std::vector<u32> inv_series(const std::vector<u32> &f, int n) {
  assert(n >= 1 && !f.empty() && f[0] != 0);
  std::vector<u32> g(1, pow_mod(f[0], MOD - 2));
  for (int m = 1; m < n;) {
    const int m2 = std::min(2 * m, n);
    std::vector<u32> fg = multiply(f, g, m2);
    fg.resize(m2, 0);
    std::vector<u32> t(m2);
    t[0] = (2 + MOD - fg[0]) % MOD;
    for (int i = 1; i < m2; ++i) t[i] = fg[i] ? MOD - fg[i] : 0;
    g = multiply(g, t, m2);
    g.resize(m2);
    m = m2;
  }
  return g;
}

// f の先頭 n 項の log (f[0] = 1)。log f = ∫ f' / f。
inline std::vector<u32> log_series(const std::vector<u32> &f, int n) {
  assert(n >= 1 && !f.empty() && f[0] == 1);
  std::vector<u32> r(n, 0);
  if (n == 1) return r;
  const std::vector<u32> iv = inv_series(f, n - 1);
  std::vector<u32> d(n - 1, 0);
  for (int i = 0; i + 1 < n && i + 1 < (int)f.size(); ++i) d[i] = (u32)((u64)f[i + 1] * (i + 1) % MOD);
  const std::vector<u32> t = multiply(d, iv, n - 1);
  std::vector<u32> inv(n, 0);
  if (n > 1) inv[1] = 1;
  for (int i = 2; i < n; ++i) inv[i] = (u32)((u64)(MOD - MOD / i) * inv[MOD % i] % MOD);
  for (int i = 1; i < n; ++i) r[i] = (u32)((u64)t[i - 1] * inv[i] % MOD);
  return r;
}
}  // namespace lgc_ref_internal

inline std::vector<unsigned> run(int n) {
  using namespace lgc_ref_internal;
  const int len = n + 1;
  std::vector<u32> fact(len, 1), ifact(len, 1), g(len, 1);
  for (int i = 1; i < len; ++i) fact[i] = (u32)((u64)fact[i - 1] * i % MOD);
  ifact[n] = pow_mod(fact[n], MOD - 2);
  for (int i = n; i >= 1; --i) ifact[i - 1] = (u32)((u64)ifact[i] * i % MOD);
  u32 total = 1, p2 = 1;  // total = 2^(i(i-1)/2)、p2 = 2^(i-1)
  for (int i = 1; i <= n; ++i) {
    total = (u32)((u64)total * p2 % MOD);
    p2 = (u32)((u64)p2 * 2 % MOD);
    g[i] = (u32)((u64)total * ifact[i] % MOD);
  }
  const std::vector<u32> lg = log_series(g, len);
  std::vector<unsigned> r(n);
  for (int i = 1; i <= n; ++i) r[i - 1] = (u32)((u64)lg[i] * fact[i] % MOD);
  return r;
}
