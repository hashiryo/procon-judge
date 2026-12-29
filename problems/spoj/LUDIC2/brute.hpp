#pragma once
// 愚直解。列を作り直しながら Ludic 数を求める。N が小さいときだけ解ける。
#include <algorithm>

struct Solver {
  const u64 n;
  u64 ans = 1;
  Solver(u64 n) : n(n) {}

  void run() {
    vector<u64> a;
    for (u64 x = 2; x <= n; ++x) a.push_back(x);
    while (!a.empty()) {
      const u64 L = a[0];
      ++ans;
      vector<u64> next;
      for (size_t i = 0; i < a.size(); ++i)
        if (i % L) next.push_back(a[i]);
      a.swap(next);
    }
  }

  u64 answer() const { return ans; }
};
