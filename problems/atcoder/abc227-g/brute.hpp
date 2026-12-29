#pragma once
// 愚直解。N 以下の素数を試し割りで求め、Legendre の公式で指数を数える (小さい N だけ)。

struct Solver {
  unsigned long long n, k;
  unsigned long long ans = 1;
  Solver(unsigned long long n, unsigned long long k) : n(n), k(k) {}

  void run() {
    for (unsigned long long p = 2; p <= n; ++p) {
      bool prime = true;
      for (unsigned long long d = 2; d * d <= p; ++d) prime = prime && p % d != 0;
      if (!prime) continue;
      unsigned long long e = 0;
      for (unsigned long long q = p; q <= n; q *= p) e += n / q - k / q - (n - k) / q;
      ans = ans * (e + 1) % 998244353;
    }
  }

  unsigned answer() const { return unsigned(ans); }
};
