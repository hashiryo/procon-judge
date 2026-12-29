#pragma once
// 参照実装。NeoLibrary を読まないので、ライブラリを直しても期待出力は変わらない。
// 同じ乗法的関数 g の和を、手で書いた Lucy の篩 (素数の個数と χ4 の和) と min_25 の篩の 2 段目で求める。
#include <cmath>

struct Solver {
  const u64 n;
  u64 ans = 0;
  Solver(u64 n) : n(n) {}

  void run() {
    u64 r = sqrtl((long double)n);
    while (r * r > n) --r;
    while ((r + 1) * (r + 1) <= n) ++r;
    auto chi_sum = [](u64 x) -> long long { return (x % 4 == 1 || x % 4 == 2 ? 1 : 0) - 1; };
    vector<long long> cs(r + 1), cl(r + 1), xs(r + 1), xl(r + 1);
    for (u64 i = 1; i <= r; ++i) cs[i] = i - 1, xs[i] = chi_sum(i), cl[i] = n / i - 1, xl[i] = chi_sum(n / i);
    vector<u32> primes;
    for (u64 p = 2; p <= r; ++p) {
      if (cs[p] == cs[p - 1]) continue;
      primes.push_back(p);
      const long long w = p % 2 == 0 ? 0 : p % 4 == 1 ? 1 : -1;
      const long long c = cs[p - 1], x = xs[p - 1];
      const u64 sq = p * p;
      for (u64 i = 1; i <= r && n / i >= sq; ++i) {
        const u64 d = i * p;
        cl[i] -= (d <= r ? cl[d] : cs[n / d]) - c;
        xl[i] -= w * ((d <= r ? xl[d] : xs[n / d]) - x);
      }
      for (u64 v = r; v >= sq; --v) cs[v] -= cs[v / p] - c, xs[v] -= w * (xs[v / p] - x);
    }
    // G(x) = Σ_{p <= x} g(p)。x は n / k か r 以下。
    auto G = [&](u64 x) -> u64 {
      const long long c = x <= r ? cs[x] : cl[n / x], chi = x <= r ? xs[x] : xl[n / x];
      return 2 * c - (c > 0) + chi;
    };
    auto g_pp = [](u64 p, int e) -> u64 { return p % 4 == 1 ? 2 * e + 1 : 1; };
    // F(x, i) = Σ_{2 <= m <= x, m の最小素因数が primes[i] 以上} g(m)。
    auto F = [&](auto &&self, u64 x, size_t i) -> u64 {
      const u64 prev = i ? primes[i - 1] : 1;
      if (x <= prev) return 0;
      u64 res = G(x) - (i ? G(prev) : 0);
      for (size_t j = i; j < primes.size() && (u64)primes[j] * primes[j] <= x; ++j) {
        const u64 p = primes[j];
        int e = 1;
        for (u64 pe = p; pe <= x / p; pe *= p, ++e) res += g_pp(p, e) * self(self, x / pe, j + 1) + g_pp(p, e + 1);
      }
      return res;
    };
    const u64 total = 1 + F(F, n, 0);
    ans = (total - n) / 2;
  }

  u64 answer() const { return ans; }
};
