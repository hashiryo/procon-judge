#pragma once
// 愚直解。3 つ組をすべて調べる。N が小さいときだけ解ける。
#include <numeric>

struct Solver {
  const vector<int> &ns;
  vector<long long> ans;
  Solver(const vector<int> &ns) : ns(ns) {}

  void run() {
    for (const int n : ns) {
      long long res = 0;
      for (int a = 1; a <= n; ++a)
        for (int b = 1; b <= n; ++b)
          if (gcd(a, b) == 1)
            for (int c = 1; c <= n; ++c) res += gcd(a, c) == 1 && gcd(b, c) == 1;
      ans.push_back(res);
    }
  }

  const vector<long long> &answer() const { return ans; }
};
