#pragma once
// 愚直解。問いごとに区間の値だけで基底を作る。小さい入力だけ。
#include <algorithm>
struct Solver {
  const vector<u32> &c;
  const vector<pair<int, int>> &queries;
  vector<u32> ans;
  Solver(const vector<u32> &c, const vector<pair<int, int>> &queries) : c(c), queries(queries) {}

  void run() {
    for (const auto &[l, r] : queries) {
      vector<u32> basis;
      for (int i = l; i < r; ++i) {
        u32 x = c[i];
        for (const u32 b : basis) x = min(x, x ^ b);
        if (x) basis.push_back(x);
      }
      u32 v = 0;
      sort(basis.rbegin(), basis.rend());
      for (const u32 b : basis) v = max(v, v ^ b);
      ans.push_back(v);
    }
  }

  const vector<u32> &answers() const { return ans; }
};
