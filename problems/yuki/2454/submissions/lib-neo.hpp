#pragma once
#include "pj.hpp"
#include "neo/base/ds/string/RollingHash.hpp"

// ローリングハッシュ (法 2^61 - 1)。部分文字列どうしの比較は、ハッシュの
// 一致を二分探索して最長共通接頭辞を出し、次の 1 文字で決める。切る位置ごとに
// O(log N)。
struct Solver {
  vector<string> cases;
  vector<i64> ans;

  explicit Solver(const vector<string> &cases) : cases(cases) {}

  void run() {
    ans.clear();
    for (auto &s : cases) {
      RollingHash rh(s);
      const int n = (int)s.size();
      i64 cnt = 0;
      for (int i = 1; i < n; ++i) cnt += rh.sub(0, i) < rh.sub(i);
      ans.push_back(cnt);
    }
  }

  const vector<i64> &answer() const { return ans; }
};
