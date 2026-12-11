#pragma once
// _shared/dynstr/SignatureString.hpp (署名の DAG の静的な文字列) だけで、異なる部分文字列の数を求める提出。
// 接尾辞を範囲の compare で並べ替え、隣り合う接尾辞の LCP の和を n (n + 1) / 2 から引く。先頭 64 文字が同じ組だけ署名の compare に降りる。特化した接尾辞配列の構築や LCP 配列の作り方は使わない。
#include <algorithm>
#include <numeric>
#include <string>
#include <vector>
#include "pj.hpp"
#include "_shared/dynstr/SignatureString.hpp"

struct Solver {
  string s;
  long long ans= 0;

  explicit Solver(const string &s): s(s) {}

  void run() {
    const int n= int(s.size());
    const SignatureString ss(s);
    vector<int> sa(n);
    std::iota(sa.begin(), sa.end(), 0);
    std::sort(sa.begin(), sa.end(), [&](int i, int j) {
      const int c= s.compare(i, 64, s, j, 64);
      if(c) return c < 0;
      return ss.compare(i, -1, ss, j, -1) < 0;
    });
    ans= (long long)n * (n + 1) / 2;
    for(int i= 0; i + 1 < n; ++i) ans-= ss.lcp(sa[i], sa[i + 1]);
  }

  long long answer() const { return ans; }
};
