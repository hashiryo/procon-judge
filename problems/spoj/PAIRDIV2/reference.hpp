#pragma once
// 参照実装。NeoLibrary を読まないので、ライブラリを直しても期待出力は変わらない。
// 約数 d ごとに、gcd(x, N) = d の x の数を N / d の素因数の包除で数え、⌊b d / N⌋ を掛けて足す。

struct Solver {
  const vector<array<u64, 3>> &queries;
  vector<u64> ans;
  Solver(const vector<array<u64, 3>> &queries) : queries(queries) {}

  void run() {
    constexpr u64 MOD = 1000000000;
    for (const auto &[n, a, b] : queries) {
      vector<pair<u64, int>> f;
      u64 rest = n;
      for (u64 p = 2; p <= 100000 && rest > 1; ++p) {
        int e = 0;
        while (rest % p == 0) rest /= p, ++e;
        if (e) f.push_back({p, e});
      }
      u64 res = 0;
      // d の指数を決めながら、残りの素因数の積 (包除の相手) を並べる。
      auto go = [&](auto &&self, size_t i, u64 d, vector<u64> &ps) -> void {
        if (i == f.size()) {
          const u64 k = (unsigned __int128)b * d / n % MOD;
          if (!k) return;
          u64 count = 0;
          auto incl = [&](auto &&s2, size_t j, u64 q, int sign) -> void {
            if (j == ps.size()) {
              count += sign > 0 ? a / q % MOD : MOD - a / q % MOD;
              return;
            }
            s2(s2, j + 1, q, sign);
            if ((unsigned __int128)q * ps[j] <= a) s2(s2, j + 1, q * ps[j], -sign);
          };
          incl(incl, 0, d, 1);
          res = (res + count % MOD * k) % MOD;
          return;
        }
        u64 pw = 1;
        for (int e = 0; e <= f[i].second; ++e, pw *= f[i].first) {
          if (e < f[i].second) ps.push_back(f[i].first);
          self(self, i + 1, d * pw, ps);
          if (e < f[i].second) ps.pop_back();
        }
      };
      vector<u64> ps;
      go(go, 0, 1, ps);
      ans.push_back(res);
    }
  }

  const vector<u64> &answer() const { return ans; }
};
