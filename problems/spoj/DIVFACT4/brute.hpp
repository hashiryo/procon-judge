#pragma once
// 愚直解。N までの素数を篩い、素数ごとに Legendre の式で指数を数える。N が小さいときだけ解ける。
struct Solver {
  const vector<array<u64, 2>> &queries;
  vector<u64> ans;
  Solver(const vector<array<u64, 2>> &queries) : queries(queries) {}

  void run() {
    for (const auto &[n, mod] : queries) {
      u64 res = 1 % mod;
      vector<char> composite(n + 1, 0);
      for (u64 p = 2; p <= n; ++p) {
        if (composite[p]) continue;
        for (u64 m = p * p; m <= n; m += p) composite[m] = 1;
        u64 v = 0;
        for (u64 x = n / p; x; x /= p) v += x;
        res = (unsigned __int128)res * (v + 1) % mod;
      }
      ans.push_back(res);
    }
  }

  const vector<u64> &answer() const { return ans; }
};
