#pragma once
// 参照実装。NeoLibrary を読まないので、ライブラリを直しても期待出力は変わらない。
// Lucy の篩 (⌊N/i⌋ の値の上の素数の個数と和) を回し、素数 p で削る合成数 (最小素因数 p) の個数 × p を足していく。
#include <cmath>

struct Solver {
  const vector<u64> &ns;
  vector<u64> ans;
  Solver(const vector<u64> &ns) : ns(ns) {}

  static u64 tri(u64 x) { return x & 1 ? x * ((x + 1) / 2) : (x / 2) * (x + 1); }

  static u64 solve(u64 n) {
    if (n < 2) return 0;
    u64 r = sqrtl((long double)n);
    while (r * r > n) --r;
    while ((r + 1) * (r + 1) <= n) ++r;
    vector<u64> cs(r + 1), cl(r + 1), ss(r + 1), sl(r + 1);
    for (u64 i = 1; i <= r; ++i) cs[i] = i - 1, ss[i] = tri(i) - 1, cl[i] = n / i - 1, sl[i] = tri(n / i) - 1;
    u64 res = 0;
    for (u64 p = 2; p <= r; ++p) {
      if (cs[p] == cs[p - 1]) continue;
      const u64 c = cs[p - 1], s = ss[p - 1], sq = p * p;
      res += p * ((p <= r ? cl[p] : cs[n / p]) - c);
      for (u64 i = 1; i <= r && n / i >= sq; ++i) {
        const u64 d = i * p;
        cl[i] -= (d <= r ? cl[d] : cs[n / d]) - c;
        sl[i] -= p * ((d <= r ? sl[d] : ss[n / d]) - s);
      }
      for (u64 v = r; v >= sq; --v) cs[v] -= cs[v / p] - c, ss[v] -= p * (ss[v / p] - s);
    }
    return res + sl[1];
  }

  void run() {
    for (const u64 n : ns) ans.push_back(solve(n));
  }

  const vector<u64> &answer() const { return ans; }
};
