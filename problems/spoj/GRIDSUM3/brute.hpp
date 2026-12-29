#pragma once
// 愚直解。マスを順に埋め、2×2 の和を調べる。R = b - a が小さいときだけ解ける。
struct Solver {
  const vector<Query> &queries;
  vector<u64> ans;
  Solver(const vector<Query> &queries) : queries(queries) {}

  void run() {
    for (const Query &q : queries) {
      const int k = q.k;
      const long long R = q.b - q.a, s = q.n - 4 * q.a;
      vector<long long> g(k * k);
      u64 total = 0;
      auto rec = [&](auto &&self, int p) -> void {
        if (p == k * k) {
          ++total;
          return;
        }
        if (p / k && p % k) {
          const long long v = s - g[p - 1] - g[p - k] - g[p - k - 1];
          if (v >= 0 && v <= R) g[p] = v, self(self, p + 1);
          return;
        }
        for (long long v = 0; v <= R; ++v) g[p] = v, self(self, p + 1);
      };
      rec(rec, 0);
      total %= 479001600;
      ans.push_back(total);
    }
  }

  const vector<u64> &answer() const { return ans; }
};
