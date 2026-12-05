#pragma once
// 愚直解。問いのたびに i から 1 文字ずつ探す。小さい入力 (gen.py の seed 1000 以上) だけで使う。
struct Solver {
  const string &s;
  explicit Solver(const string &s) : s(s) {}
  int next(int i, int c) const {
    const int n = (int)s.size();
    for (int j = i; j < n; ++j)
      if (s[j] == 'a' + c) return j;
    return n;
  }
};
