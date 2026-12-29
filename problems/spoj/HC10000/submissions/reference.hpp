#pragma once
// 参照実装。同じ回数の並びを、区切りの列を積んだスタックで先頭から順にたどる (提出とは別の書き方)。
struct Solver {
  static constexpr u64 MOD = 1000000000;
  const vector<u64> &ns;
  vector<u64> ans;
  Solver(const vector<u64> &ns) : ns(ns) {}

  void run() {
    static u64 L[60][60], F[60][60], W[60][60];
    for (int n = 0; n < 60; ++n)
      for (int k = 0; k <= n; ++k) {
        if (k == 0 || k == n) {
          const u64 f = k == 0 ? 1 : n + 1;
          L[n][k] = 1, F[n][k] = f, W[n][k] = f;
        } else {
          L[n][k] = L[n - 1][k - 1] + L[n - 1][k];
          F[n][k] = F[n - 1][k - 1] + F[n - 1][k];
          W[n][k] = (W[n - 1][k - 1] + L[n - 1][k - 1] % MOD * (F[n - 1][k] % MOD) + W[n - 1][k]) % MOD;
        }
      }
    for (u64 rest : ns) {
      u64 res = 0, value = 1;
      vector<pair<int, int>> stack;  // 次にたどる区切り (末尾が先)。(-1, f) は回数 f の値 1 つ。
      int m = 0;
      stack.push_back({-1, 2});
      while (rest) {
        if (stack.empty()) {
          ++m;
          const int n = m - 1;
          stack.push_back({-1, n + 2});
          for (int k = n - 1; k >= 0; --k) stack.push_back({n, k});
        }
        const auto [n, k] = stack.back();
        stack.pop_back();
        if (n < 0) {
          const u64 c = min<u64>(rest, k);
          res = (res + value % MOD * c) % MOD;
          rest -= c, ++value;
        } else if (rest >= F[n][k]) {
          res = (res + (value - 1) % MOD * (F[n][k] % MOD) + W[n][k]) % MOD;
          rest -= F[n][k], value += L[n][k];
        } else if (k == 0 || k == n) {
          res = (res + value % MOD * (rest % MOD)) % MOD;
          rest = 0;
        } else {
          stack.push_back({n - 1, k});
          stack.push_back({n - 1, k - 1});
        }
      }
      ans.push_back(res);
    }
  }

  const vector<u64> &answer() const { return ans; }
};
