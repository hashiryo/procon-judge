#pragma once
// 値 v が列に現れる回数 f(v) は、f(1) = 2 で、2^{m-1} < v <= 2^m の値については (n = m - 1 として)
// Q(n,0) Q(n,1) ... Q(n,n-1) [n+2] と並ぶ。Q(n,0) = [1]、Q(n,n) = [n+1]、Q(n,k) = Q(n-1,k-1) Q(n-1,k) (Kubo–Vakil の構造)。
// Q(n,k) ごとに値の個数 L、回数の和 F、W = Σ i f_i (i は区間の中の 1 始まりの番号、mod 10^9) を作っておき、
// 先頭の n 項を上の区切りから順に取る。

struct Solver {
  static constexpr u64 MOD = 1000000000;
  struct Seg {
    u64 L, F, W;
  };
  const vector<u64> &ns;
  vector<u64> ans;
  Seg q[60][60];
  Solver(const vector<u64> &ns) : ns(ns) {}

  static Seg leaf(u64 f) { return {1, f, f % MOD}; }
  static Seg join(const Seg &a, const Seg &b) { return {a.L + b.L, a.F + b.F, (a.W + a.L % MOD * (b.F % MOD) + b.W) % MOD}; }

  // 値が start + 1 から始まる Q(n, k) の先頭から、残り rest 項を取る。
  void take(int n, int k, u64 start, u64 &rest, u64 &res) const {
    if (!rest) return;
    const Seg &s = q[n][k];
    if (rest >= s.F) {
      res = (res + start % MOD * (s.F % MOD) + s.W) % MOD;
      rest -= s.F;
    } else if (k == 0 || k == n) {
      res = (res + (start + 1) % MOD * (rest % MOD)) % MOD;
      rest = 0;
    } else {
      take(n - 1, k - 1, start, rest, res);
      take(n - 1, k, start + q[n - 1][k - 1].L, rest, res);
    }
  }

  void run() {
    for (int n = 0; n < 60; ++n) {
      q[n][0] = leaf(1);
      if (n) q[n][n] = leaf(n + 1);
      for (int k = 1; k < n; ++k) q[n][k] = join(q[n - 1][k - 1], q[n - 1][k]);
    }
    for (u64 rest : ns) {
      u64 res = min<u64>(rest, 2);
      rest -= res;
      for (int m = 1; rest; ++m) {
        const int n = m - 1;
        u64 start = u64(1) << (m - 1);
        for (int k = 0; k < n && rest; ++k) take(n, k, start, rest, res), start += q[n][k].L;
        if (rest) {
          const u64 c = min<u64>(rest, n + 2);
          res = (res + (start + 1) % MOD * c) % MOD;
          rest -= c;
        }
      }
      ans.push_back(res % MOD);
    }
  }

  const vector<u64> &answer() const { return ans; }
};
