#pragma once
// 参照実装。NeoLibrary を読まないので、ライブラリを直しても期待出力は変わらない。
// 同じ標本点ずらしを、手で書いた NTT (素数 4 つ) で回す。法が小さくても大きくても同じ道を使う。
#include <algorithm>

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

  static constexpr u64 NP[4] = {998244353, 985661441, 754974721, 469762049};
  static constexpr u64 NG[4] = {3, 3, 11, 3};

  static void ntt(vector<u32> &a, bool inverse, int i) {
    const u64 q = NP[i];
    const size_t n = a.size();
    for (size_t x = 1, y = 0; x < n; ++x) {
      size_t bit = n >> 1;
      for (; y & bit; bit >>= 1) y ^= bit;
      y ^= bit;
      if (x < y) swap(a[x], a[y]);
    }
    for (size_t len = 2; len <= n; len <<= 1) {
      u64 w = power(NG[i], (q - 1) / len, q);
      if (inverse) w = power(w, q - 2, q);
      vector<u32> tw(len / 2);
      u64 c = 1;
      for (auto &t : tw) t = c, c = c * w % q;
      for (size_t s = 0; s < n; s += len)
        for (size_t k = 0; k < len / 2; ++k) {
          const u64 u = a[s + k], v = (u64)a[s + k + len / 2] * tw[k] % q;
          a[s + k] = u + v >= q ? u + v - q : u + v;
          a[s + k + len / 2] = u >= v ? u - v : u + q - v;
        }
    }
    if (inverse) {
      const u64 ni = power(n % q, q - 2, q);
      for (auto &x : a) x = x * ni % q;
    }
  }

  static vector<u64> conv(const vector<u64> &a, const vector<u64> &b, u64 p) {
    const size_t len = a.size() + b.size() - 1;
    size_t n = 1;
    while (n < len) n <<= 1;
    vector<u32> r[4];
    for (int i = 0; i < 4; ++i) {
      vector<u32> x(n, 0), y(n, 0);
      for (size_t k = 0; k < a.size(); ++k) x[k] = a[k] % NP[i];
      for (size_t k = 0; k < b.size(); ++k) y[k] = b[k] % NP[i];
      ntt(x, false, i), ntt(y, false, i);
      for (size_t k = 0; k < n; ++k) x[k] = (u64)x[k] * y[k] % NP[i];
      ntt(x, true, i);
      r[i] = x;
    }
    u64 inv[4][4], pre[4], acc = 1;
    for (int i = 0; i < 4; ++i) {
      pre[i] = acc;
      for (int j = 0; j < i; ++j) inv[i][j] = power(NP[j] % NP[i], NP[i] - 2, NP[i]);
      acc = mul(acc, NP[i] % p, p);
    }
    vector<u64> res(len);
    for (size_t k = 0; k < len; ++k) {
      u64 v[4], x = 0;
      for (int i = 0; i < 4; ++i) {
        u64 t = r[i][k];
        for (int j = 0; j < i; ++j) t = (t + NP[i] - v[j] % NP[i]) * inv[i][j] % NP[i];
        v[i] = t;
        x = (x + mul(t, pre[i], p)) % p;
      }
      res[k] = x;
    }
    return res;
  }

  static vector<u64> shift(const vector<u64> &h, u64 m, u64 p) {
    const u64 d = h.size() - 1;
    vector<u64> f(d + 1, 1), g(d + 1, 1);
    for (u64 i = 1; i <= d; ++i) f[i] = mul(f[i - 1], i, p);
    g[d] = power(f[d], p - 2, p);
    for (u64 i = d; i; --i) g[i - 1] = mul(g[i], i, p);
    vector<u64> a(d + 1), pts(2 * d + 1), b(2 * d + 1);
    for (u64 i = 0; i <= d; ++i) {
      a[i] = mul(h[i], mul(g[i], g[d - i], p), p);
      if ((d - i) & 1) a[i] = (p - a[i]) % p;
    }
    vector<u64> pre(2 * d + 2, 1);
    for (u64 j = 0; j <= 2 * d; ++j) pts[j] = (m + p - d % p + j) % p, pre[j + 1] = mul(pre[j], pts[j], p);
    u64 iv = power(pre[2 * d + 1], p - 2, p);
    for (u64 j = 2 * d + 1; j--;) b[j] = mul(iv, pre[j], p), iv = mul(iv, pts[j], p);
    const vector<u64> c = conv(a, b, p);
    vector<u64> res(d + 1);
    u64 prod = pre[d + 1];
    for (u64 k = 0; k <= d; ++k) {
      res[k] = mul(prod, c[k + d], p);
      if (k < d) prod = mul(prod, mul(pts[d + k + 1], b[k], p), p);
    }
    return res;
  }

  static u64 factorial(u64 m, u64 p) {
    if (m <= 100000) {
      u64 r = 1 % p;
      for (u64 i = 2; i <= m; ++i) r = mul(r, i, p);
      return r;
    }
    u64 B = 1;
    while (B * B < m) B <<= 1;
    const u64 ib = power(B, p - 2, p);
    vector<u64> g = {1, (B + 1) % p};
    for (u64 d = 1; d < B; d <<= 1) {
      const u64 dib = mul(d, ib, p);
      const vector<u64> g1 = shift(g, d + 1, p), h0 = shift(g, dib, p), h1 = shift(g, (dib + d + 1) % p, p);
      vector<u64> next(2 * d + 1);
      for (u64 x = 0; x <= 2 * d; ++x) next[x] = mul(x <= d ? g[x] : g1[x - d - 1], x <= d ? h0[x] : h1[x - d - 1], p);
      g = next;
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

  void run() {
    for (const auto &[n, p] : queries) {
      if (n >= p) {
        ans.push_back(0);
      } else if (n <= p / 2) {
        ans.push_back(factorial(n, p));
      } else {
        const u64 r = power(factorial(p - 1 - n, p), p - 2, p);
        ans.push_back((p - n) % 2 ? (p - r) % p : r);
      }
    }
  }

  const vector<u64> &answer() const { return ans; }
};
