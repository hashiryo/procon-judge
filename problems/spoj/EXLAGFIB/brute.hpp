#pragma once
// 愚直解。漸化式を n まで順に計算する。n が小さいときだけ解ける。
struct Solver {
  const vector<Query> &queries;
  vector<u32> ans;
  Solver(const vector<Query> &queries) : queries(queries) {}

  void run() {
    constexpr u64 P = 1000000037;
    for (const auto &[n, j, k, b, c] : queries) {
      vector<u64> a(n + 1, 0);
      for (u32 i = k - 1; i <= n; ++i) a[i] = i == k - 1 ? 1 : (b * a[i - j] + c * a[i - k]) % P;
      ans.push_back(a[n]);
    }
  }

  const vector<u32> &answer() const { return ans; }
};
