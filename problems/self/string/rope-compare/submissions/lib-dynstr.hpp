#pragma once
// procon-judge の problems/_shared/dynstr/SignatureString.hpp (署名の DAG で表した永続の文字列) を使う提出。
// コピー＆ペーストは substr と insert で、部分列の大小は範囲を受ける compare で比べる (問いごとに木を切り出さない)。
// 署名を詰める gc はまだ無いので、ここでは呼ばない。
#define DYNASTR_PRIORITY_SALT 2
#include "_shared/dynstr/SignatureString.hpp"

struct Solver {
  SignatureString s;
  int m;
  explicit Solver(const string &t, int mm) : s(t), m(mm) {}
  void copy_paste(int a, int b, int c) {
    const SignatureString t = s.substr(a, b - a);
    s.insert(c, t);
    s.truncate(m);
  }
  int compare(int a, int b, int c, int d) {
    return s.compare(a, b - a, s, c, d - c);
  }
};
