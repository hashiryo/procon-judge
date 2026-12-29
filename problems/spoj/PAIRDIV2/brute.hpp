#pragma once
// 愚直解。組をすべて調べる。a, b が小さいときだけ解ける。
struct Solver {
  const vector<array<u64, 3>> &queries;
  vector<u64> ans;
  Solver(const vector<array<u64, 3>> &queries) : queries(queries) {}

  void run() {
    for (const auto &[n, a, b] : queries) {
      u64 res = 0;
      for (u64 x = 1; x <= a; ++x)
        for (u64 y = 1; y <= b; ++y) res += x * y % n == 0;
      ans.push_back(res % 1000000000);
    }
  }

  const vector<u64> &answer() const { return ans; }
};
