#pragma once
// 参照実装。M = max(K, ⌊√N⌋) 以下の素数の指数は Legendre の公式 Σ (N/p^j - K/p^j - (N-K)/p^j) で数え、分子の区間から
// M 以下の素因数を割り算で除いて 1 より大きく残った数 (M より大きい素数が 1 個) は、約数の個数を 2 倍する。

struct Solver {
  unsigned long long n, k;
  unsigned long long ans = 1;
  Solver(unsigned long long n, unsigned long long k) : n(n), k(k) {}

  void run() {
    constexpr unsigned long long MD = 998244353;
    if (k == 0) return;
    unsigned long long s = 0;
    while ((s + 1) * (s + 1) <= n) ++s;
    const unsigned long long m = max(k, s);
    vector<char> composite(m + 1, 0);
    vector<unsigned long long> rem(k);
    for (unsigned long long i = 0; i < k; ++i) rem[i] = n - k + 1 + i;
    for (unsigned long long p = 2; p <= m; ++p) {
      if (composite[p]) continue;
      for (unsigned long long q = p * p; q <= m; q += p) composite[q] = 1;
      unsigned long long e = 0;
      for (unsigned long long q = p; q <= n; q *= p) {
        e += n / q - k / q - (n - k) / q;
        if (q > n / p) break;
      }
      if (e) ans = ans * ((e + 1) % MD) % MD;
      for (unsigned long long x = (n - k) / p * p + p; x <= n; x += p)
        while (rem[x - (n - k + 1)] % p == 0) rem[x - (n - k + 1)] /= p;
    }
    for (unsigned long long r : rem)
      if (r > 1) ans = ans * 2 % MD;
  }

  unsigned answer() const { return unsigned(ans); }
};
