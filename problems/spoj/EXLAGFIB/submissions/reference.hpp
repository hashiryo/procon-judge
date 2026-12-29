#pragma once
// 参照実装。NeoLibrary を読まないので、ライブラリを直しても期待出力は変わらない。
// 法 421 × 563 × 4219 の素数ごとに階乗の表を作り、Lucas の定理で二項係数を求めて中国剰余定理で合わせる。

struct Solver {
  static constexpr u64 M = 1000000037;
  const vector<Query> &queries;
  vector<u32> ans;
  Solver(const vector<Query> &queries) : queries(queries) {}

  static u64 power(u64 b, u64 e, u64 m) {
    u64 r = 1;
    for (b %= m; e; e >>= 1, b = b * b % m)
      if (e & 1) r = r * b % m;
    return r;
  }

  struct Lucas {
    u64 p;
    vector<u64> f, g;
    explicit Lucas(u64 p) : p(p), f(p, 1), g(p, 1) {
      for (u64 i = 1; i < p; ++i) f[i] = f[i - 1] * i % p;
      for (u64 i = 0; i < p; ++i) g[i] = power(f[i], p - 2, p);
    }
    u64 operator()(u64 n, u64 r) const {
      u64 res = 1;
      for (; r; n /= p, r /= p) {
        const u64 a = n % p, b = r % p;
        if (b > a) return 0;
        res = res * f[a] % p * g[b] % p * g[a - b] % p;
      }
      return res;
    }
  };

  void run() {
    const Lucas lucas[3] = {Lucas(421), Lucas(563), Lucas(4219)};
    for (const auto &[n, j, k, b, c] : queries) {
      if (n + 1 < k) {
        ans.push_back(0);
        continue;
      }
      const u64 N = n - (k - 1);
      u64 res = 0;
      for (u64 t = 0; t * k <= N; ++t) {
        const u64 r = N - t * k;
        if (r % j) continue;
        const u64 s = r / j;
        u64 x = 0, mod = 1;
        for (const Lucas &l : lucas) {
          const u64 v = l(s + t, t);
          const u64 h = (v + l.p - x % l.p) % l.p * power(mod % l.p, l.p - 2, l.p) % l.p;
          x += mod * h, mod *= l.p;
        }
        res = (res + x * power(b, s, M) % M * power(c, t, M)) % M;
      }
      ans.push_back(res);
    }
  }

  const vector<u32> &answer() const { return ans; }
};
