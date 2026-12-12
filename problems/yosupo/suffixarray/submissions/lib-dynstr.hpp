#pragma once
// _shared/dynstr/SignatureString.hpp (署名の DAG の静的な文字列) だけで接尾辞配列を作る提出。
// 接尾辞の大小は位置を受ける compare で決める。先頭 64 文字が違えばそれだけで大小が決まるので、先頭 64 文字が同じ組だけ署名の compare に降りる。特化した接尾辞配列の構築は使わない。
#include <algorithm>
#include <numeric>
#include <string>
#include <vector>
#include "pj.hpp"
#define DYNASTR_PRIORITY_SALT 2
#include "_shared/dynstr/SignatureString.hpp"

struct Solver {
  string s;
  vector<int> sa;

  explicit Solver(const string &s): s(s) {}

  void run() {
    const int n= int(s.size());
    const SignatureString ss(s);
    sa.resize(n);
    std::iota(sa.begin(), sa.end(), 0);
    std::sort(sa.begin(), sa.end(), [&](int i, int j) {
      const int c= s.compare(i, 64, s, j, 64);
      if(c) return c < 0;
      return ss.compare(i, -1, ss, j, -1) < 0;
    });
  }

  const vector<int> &answer() const { return sa; }
};
