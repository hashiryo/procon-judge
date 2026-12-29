#pragma once
// 愚直解。1 から N まで順に掛ける。N が小さいときだけ解ける。
struct Solver {
  const vector<array<u64, 2>> &queries;
  vector<u64> ans;
  Solver(const vector<array<u64, 2>> &queries) : queries(queries) {}

  void run() {
    for (const auto &[n, p] : queries) {
      u64 r = n >= p ? 0 : 1 % p;
      for (u64 i = 2; i <= n && r; ++i) r = (unsigned __int128)r * i % p;
      ans.push_back(r);
    }
  }

  const vector<u64> &answer() const { return ans; }
};
