#pragma once
// N >= P なら 0。N > P / 2 なら Wilson の定理で N! = (-1)^{P-N} / (P-1-N)! にする。残りの m! は、
// - m <= 2 * 10^6 なら順に掛ける。
// - P < 2^30 なら FactorialLarge (実行時の法の ZMod<0> と Crt)。
// - それより大きい P は、g(x) = Π_{i=1}^{B} (x B + i) の値を、標本点ずらしで次数を倍々にして求める (Bostan–Gaudry–Schost)。
//   法が 10^11 まであるので、畳み込みは NTT の素数 4 つ (積は約 2^118) で行い、Garner で法 P に落とす。
#include <algorithm>
#include <cmath>
#include "neo/base/core/algebra/ZMod.hpp"
#include "neo/base/core/convolve/convolve.hpp"
#include "neo/base/core/convolve/crt.hpp"
#include "neo/base/core/convolve/ntt.hpp"
#include "neo/base/core/nt/factorial_large.hpp"

struct Solver {
  const vector<array<u64, 2>> &queries;
  vector<u64> ans;
  Solver(const vector<array<u64, 2>> &queries) : queries(queries) {}

  static u64 mul(u64 a, u64 b, u64 p) { return (unsigned __int128)a * b % p; }
  static u64 power(u64 b, u64 e, u64 p) {
    u64 r = 1 % p;
    for (; e; e >>= 1, b = mul(b, b, p))
      if (e & 1) r = mul(r, b, p);
    return r;
  }

  static constexpr u32 NP[4] = {998244353, 985661441, 754974721, 469762049};

  template <u32 Q> static vector<u32> conv_q(const vector<u64> &a, const vector<u64> &b) {
    vector<ZMod<Q>> x(a.begin(), a.end()), y(b.begin(), b.end());
    const auto z = convolve<Ntt>(x, y);
    vector<u32> res(z.size());
    for (size_t i = 0; i < z.size(); ++i) res[i] = z[i].val();
    return res;
  }

  // a, b (各要素は p 未満) の畳み込みを法 p で返す。
  static vector<u64> conv(const vector<u64> &a, const vector<u64> &b, u64 p) {
    const vector<u32> r[4] = {conv_q<NP[0]>(a, b), conv_q<NP[1]>(a, b), conv_q<NP[2]>(a, b), conv_q<NP[3]>(a, b)};
    u64 inv[4][4], pre[4], acc = 1;
    for (int i = 0; i < 4; ++i) {
      pre[i] = acc;
      for (int j = 0; j < i; ++j) inv[i][j] = power(NP[j] % NP[i], NP[i] - 2, NP[i]);
      acc = mul(acc, NP[i] % p, p);
    }
    vector<u64> res(r[0].size());
    for (size_t k = 0; k < res.size(); ++k) {
      u64 v[4];
      for (int i = 0; i < 4; ++i) {
        u64 t = r[i][k];
        for (int j = 0; j < i; ++j) t = (t + NP[i] - v[j] % NP[i]) * inv[i][j] % NP[i];
        v[i] = t;
      }
      u64 x = 0;
      for (int i = 0; i < 4; ++i) x = (x + mul(v[i], pre[i], p)) % p;
      res[k] = x;
    }
    return res;
  }

  // h(0..d) (次数 d 以下) から h(m..m+d) を返す。
  static vector<u64> shift(const vector<u64> &h, u64 m, u64 p) {
    const u64 d = h.size() - 1;
    vector<u64> fact(d + 1, 1), ifact(d + 1, 1);
    for (u64 i = 1; i <= d; ++i) fact[i] = mul(fact[i - 1], i, p);
    ifact[d] = power(fact[d], p - 2, p);
    for (u64 i = d; i; --i) ifact[i - 1] = mul(ifact[i], i, p);
    vector<u64> a(d + 1), pts(2 * d + 1), pre(2 * d + 2, 1), b(2 * d + 1);
    for (u64 i = 0; i <= d; ++i) {
      a[i] = mul(h[i], mul(ifact[i], ifact[d - i], p), p);
      if ((d - i) & 1) a[i] = (p - a[i]) % p;
    }
    for (u64 j = 0; j <= 2 * d; ++j) pts[j] = (m + p - d % p + j) % p, pre[j + 1] = mul(pre[j], pts[j], p);
    u64 inv = power(pre[2 * d + 1], p - 2, p);
    for (u64 j = 2 * d + 1; j--;) b[j] = mul(inv, pre[j], p), inv = mul(inv, pts[j], p);
    const vector<u64> c = conv(a, b, p);
    vector<u64> res(d + 1);
    u64 prod = 1;
    for (u64 j = 0; j <= d; ++j) prod = mul(prod, pts[j], p);
    for (u64 k = 0; k <= d; ++k) {
      res[k] = mul(prod, c[k + d], p);
      prod = mul(prod, mul(pts[d + k + 1 > 2 * d ? 2 * d : d + k + 1], b[k], p), p);
    }
    return res;
  }

  static u64 big_factorial(u64 m, u64 p) {
    u64 B = 1;
    while (B * B < m) B <<= 1;
    const u64 ib = power(B, p - 2, p);
    vector<u64> g = {1, (B + 1) % p};
    for (u64 d = 1; d < B; d <<= 1) {
      const u64 dib = mul(d, ib, p);
      vector<u64> g1 = shift(g, d + 1, p), h0 = shift(g, dib, p), h1 = shift(g, (dib + d + 1) % p, p);
      g.insert(g.end(), g1.begin(), g1.end());
      h0.insert(h0.end(), h1.begin(), h1.end());
      g.resize(2 * d + 1), h0.resize(2 * d + 1);
      for (u64 x = 0; x <= 2 * d; ++x) g[x] = mul(g[x], h0[x], p);
      // 次数を 2d にしたあと、次の段に向けて g_{2d} を持つ。
    }
    const u64 K = m / B;
    u64 res = 1;
    for (u64 k = 0; k < min<u64>(K, B + 1); ++k) res = mul(res, g[k], p);
    for (u64 start = B + 1; start < K; start += B + 1) {
      const vector<u64> more = shift(g, start, p);
      for (u64 k = start; k < min(K, start + B + 1); ++k) res = mul(res, more[k - start], p);
    }
    for (u64 i = K * B + 1; i <= m; ++i) res = mul(res, i, p);
    return res;
  }

  static u64 small_factorial(u64 m, u64 p) {
    if (m <= 2000000) {
      u64 r = 1 % p;
      if (p < (1ull << 32))
        for (u64 i = 2; i <= m; ++i) r = r * i % p;
      else
        for (u64 i = 2; i <= m; ++i) r = mul(r, i, p);
      return r;
    }
    if (p < (1u << 30)) {
      using Z = ZMod<0>;
      Z::set_mod(p);
      int lg = 1;
      while ((1ull << (2 * lg)) < m) ++lg;
      return FactorialLarge<Z, Crt>(lg).fact(m).val();
    }
    return big_factorial(m, p);
  }

  static u64 solve(u64 n, u64 p) {
    if (n >= p) return 0;
    if (n <= p / 2) return small_factorial(n, p);
    u64 r = power(small_factorial(p - 1 - n, p), p - 2, p);
    return (p - n) % 2 ? (p - r) % p : r;
  }

  void run() {
    for (const auto &[n, p] : queries) ans.push_back(solve(n, p));
  }

  const vector<u64> &answer() const { return ans; }
};
