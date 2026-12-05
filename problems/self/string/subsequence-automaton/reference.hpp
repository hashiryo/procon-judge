#pragma once
// 参照実装。NeoLibrary を include しない。表の幅 (文字の種類) を、文字列に出る最大の文字から決めて実行時に持つ。
// 文字列に出ない文字を問われたら、その文字はどこにも出ないので n を返す。
#include <algorithm>
#include <cstring>
#include <string>
#include <vector>

struct Solver {
  int n, sig;
  vector<int> nxt;  // 行 i の列 c が next(i, c)
  explicit Solver(const string &s) : n((int)s.size()) {
    sig = 1;
    for (char ch : s) sig = max(sig, ch - 'a' + 1);
    nxt.assign((size_t)(n + 1) * sig, n);
    for (int i = n; i--;) {
      int *row = nxt.data() + (size_t)i * sig;
      memcpy(row, row + sig, sizeof(int) * (size_t)sig);
      row[s[i] - 'a'] = i;
    }
  }
  int next(int i, int c) const { return c >= sig ? n : nxt[(size_t)i * sig + c]; }
};
