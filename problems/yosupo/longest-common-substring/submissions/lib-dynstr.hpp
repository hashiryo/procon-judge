#pragma once
// _shared/dynstr/SignatureString.hpp (署名の DAG の静的な文字列) だけで最長の共通部分文字列を求める提出。
// s と t を英小文字でない区切りの文字でつないだ文字列の接尾辞を範囲の compare で並べ替え、別の文字列から始まる隣り合う接尾辞の LCP の最大を取る。
// 先頭 64 文字が同じ組だけ署名の compare に降りる。特化した接尾辞配列の構築や LCP 配列の作り方は使わない。
#include <algorithm>
#include <array>
#include <numeric>
#include <string>
#include <vector>
#include "pj.hpp"
#define DYNASTR_PRIORITY_SALT 2
#include "_shared/dynstr/SignatureString.hpp"

struct Solver {
  string s, t;
  array<int, 4> ans{};

  Solver(const string &s, const string &t): s(s), t(t) {}

  void run() {
    const int n= int(s.size());
    const string u= s + "$" + t;
    const int N= int(u.size());
    const SignatureString su(u);
    vector<int> sa(N);
    std::iota(sa.begin(), sa.end(), 0);
    std::sort(sa.begin(), sa.end(), [&](int i, int j) {
      const int c= u.compare(i, 64, u, j, 64);
      if(c) return c < 0;
      return su.compare(i, -1, su, j, -1) < 0;
    });
    int len= 0, a= 0, c= 0;
    for(int i= 0; i + 1 < N; ++i) {
      const int x= sa[i], y= sa[i + 1];
      if((x < n && y > n) || (y < n && x > n)) {
        const int l= su.lcp(x, y);
        if(l > len) {
          len= l;
          a= std::min(x, y);
          c= std::max(x, y) - n - 1;
        }
      }
    }
    ans= {a, a + len, c, c + len};
  }

  array<int, 4> answer() const { return ans; }
};
