#pragma once
// 愚直解。std::string を毎回作り直す。小さい入力 (gen.py の seed 1000 以上) でだけ使う。
struct Solver {
  string s;
  int m;
  explicit Solver(const string &t, int mm) : s(t), m(mm) {}
  void copy_paste(int a, int b, int c) {
    const string t = s.substr(a, b - a);
    s.insert(c, t);
    if ((int)s.size() > m) s.resize(m);
  }
  int compare(int a, int b, int c, int d) {
    const int x = s.compare(a, b - a, s, c, d - c);
    return x < 0 ? -1 : x > 0 ? 1 : 0;
  }
};
